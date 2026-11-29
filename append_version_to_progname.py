Import("env")

with open("version.txt") as fp:
    version = fp.readline().strip()
    env.Replace(PROGNAME="firmware_%s" % version.replace(".", "_"))
