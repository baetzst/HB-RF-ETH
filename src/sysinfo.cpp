/* 
 *  sysinfo.cpp is part of the HB-RF-ETH firmware - https://github.com/alexreinert/HB-RF-ETH
 *  
 *  Copyright 2022 Alexander Reinert
 *  
 *  The HB-RF-ETH firmware is licensed under a
 *  Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International License.
 *  
 *  You should have received a copy of the license along with this
 *  work.  If not, see <http://creativecommons.org/licenses/by-nc-sa/4.0/>.
 *  
 *  Unless required by applicable law or agreed to in writing, software
 *  distributed under the License is distributed on an "AS IS" BASIS,
 *  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *  See the License for the specific language governing permissions and
 *  limitations under the License.
 *  
 */

#include "sysinfo.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_ota_ops.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "pins.h"

#define DEFAULT_VREF 1100

static const char *TAG = "SysInfo";

static double _cpuUsage;
static char _serial[13];
static const char *_currentVersion;
static board_type_t _board;

void updateCPUUsageTask(void *arg)
{
    TaskStatus_t *taskStatus = (TaskStatus_t *)malloc(25 * sizeof(TaskStatus_t));

    TaskHandle_t idle0Task = xTaskGetIdleTaskHandleForCPU(0);
    TaskHandle_t idle1Task = xTaskGetIdleTaskHandleForCPU(1);

    uint32_t totalRunTime = 0, idleRunTime = 0, lastTotalRunTime = 0, lastIdleRunTime = 0;

    for (;;)
    {
        vTaskDelay(1000 / portTICK_PERIOD_MS);

        UBaseType_t taskCount = uxTaskGetSystemState(taskStatus, 25, &totalRunTime);

        idleRunTime = 0;

        if (totalRunTime > 0)
        {
            for (int i = 0; i < taskCount; i++)
            {
                TaskStatus_t ts = taskStatus[i];

                if (ts.xHandle == idle0Task || ts.xHandle == idle1Task)
                {
                    idleRunTime += ts.ulRunTimeCounter;
                }
            }
        }

        _cpuUsage = 100.0 - ((idleRunTime - lastIdleRunTime) * 100.0 / ((totalRunTime - lastTotalRunTime) * 2));

        lastIdleRunTime = idleRunTime;
        lastTotalRunTime = totalRunTime;
    }

    free(taskStatus);
    vTaskDelete(NULL);
}

static uint32_t get_voltage(adc_unit_t adc_unit, adc_channel_t adc_channel, adc_bitwidth_t adc_width, adc_atten_t adc_atten)
{
    adc_oneshot_unit_handle_t adc_handle = NULL;
    adc_oneshot_unit_init_cfg_t unit_cfg = {};
    unit_cfg.unit_id = adc_unit;
    unit_cfg.ulp_mode = ADC_ULP_MODE_DISABLE;

    if (adc_oneshot_new_unit(&unit_cfg, &adc_handle) != ESP_OK)
    {
        return 0;
    }

    adc_oneshot_chan_cfg_t chan_cfg = {};
    chan_cfg.atten = adc_atten;
    chan_cfg.bitwidth = adc_width;
    adc_oneshot_config_channel(adc_handle, adc_channel, &chan_cfg);

    int raw = 0;
    adc_oneshot_read(adc_handle, adc_channel, &raw);

    int voltage = 0;
    adc_cali_handle_t cali_handle = NULL;
    adc_cali_line_fitting_config_t cali_cfg = {};
    cali_cfg.unit_id = adc_unit;
    cali_cfg.atten = adc_atten;
    cali_cfg.bitwidth = adc_width;
    cali_cfg.default_vref = DEFAULT_VREF;

    if (adc_cali_create_scheme_line_fitting(&cali_cfg, &cali_handle) == ESP_OK)
    {
        adc_cali_raw_to_voltage(cali_handle, raw, &voltage);
        adc_cali_delete_scheme_line_fitting(cali_handle);
    }

    adc_oneshot_del_unit(adc_handle);

    return voltage;
}

board_type_t detectBoard()
{
    uint32_t voltage = get_voltage(BOARD_REV_SENSE_UNIT, BOARD_REV_SENSE_CHANNEL, ADC_BITWIDTH_10, ADC_ATTEN_DB_12);

    switch (voltage) // R31/R32
    {
    case 400 ... 700: // 10K/2K
        return BOARD_TYPE_REV_1_10_PUB;

    case 1500 ... 1800: // 10K/10K
        return BOARD_TYPE_REV_1_8_SK;

    case 2600 ... 2900: // 2K/10K
        return BOARD_TYPE_REV_1_8_PUB;

    case 2901 ... 3200: // 1K/12K
        return BOARD_TYPE_REV_1_10_SK;

    default:
        ESP_LOGW(TAG, "Could not determine board, voltage: %u", (unsigned int)voltage);
        return BOARD_TYPE_UNKNOWN;
    }
}

SysInfo::SysInfo()
{
    xTaskCreate(updateCPUUsageTask, "UpdateCPUUsage", 4096, NULL, 3, NULL);

    uint8_t baseMac[6];
    esp_read_mac(baseMac, ESP_MAC_ETH);
    snprintf(_serial, sizeof(_serial), "%02X%02X%02X%02X%02X%02X", baseMac[0], baseMac[1], baseMac[2], baseMac[3], baseMac[4], baseMac[5]);

    _currentVersion = esp_ota_get_app_description()->version;

    _board = detectBoard();
}

double SysInfo::getCpuUsage()
{
    return _cpuUsage;
}

double SysInfo::getMemoryUsage()
{
    multi_heap_info_t info;
    heap_caps_get_info(&info, MALLOC_CAP_INTERNAL);

    return 100.0 - (info.total_free_bytes * 100.0 / (info.total_free_bytes + info.total_allocated_bytes));
}

const char *SysInfo::getSerialNumber()
{
    return _serial;
}

board_type_t SysInfo::getBoardType()
{
    return _board;
}

const char *SysInfo::getCurrentVersion()
{
    return _currentVersion;
}
