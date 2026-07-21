Import("env")

# lunar_calendar.c uses the compact astronomical conversion algorithm.
# Append libm as a linker library so order is handled correctly by SCons.
env.Append(LIBS=["m"])
