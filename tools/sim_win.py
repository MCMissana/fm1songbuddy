# env:sim-win: the simulator on Windows, compiled by zig (a C++ compiler that pip installs: nothing else to set up):
#   pip install platformio ziglang
#   pio run -e sim-win
Import("env")

ZIG = '"$PYTHONEXE" -m ziglang '
tool = env.Tool


# PlatformIO's native platform looks for gcc, then g++, after this script: whatever it finds, zig instead
def zigTool(name, *args, **kw):
    r = tool(name, *args, **kw)
    if name == "g++":
        env.Replace(CC=ZIG + "cc", CXX=ZIG + "c++", LINK=ZIG + "c++", AR=ZIG + "ar", RANLIB=ZIG + "ranlib")
    return r


env.Tool = zigTool
