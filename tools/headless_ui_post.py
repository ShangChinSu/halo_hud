Import("env")


def run_headless_ui(source, target, env):
    program = env.subst("$PROGPATH")
    if env.Execute('"{}" build/ui-snapshots'.format(program)):
        return 1
    if env.Execute("python3 tools/bmp_to_png.py build/ui-snapshots"):
        return 1
    return env.Execute("python3 tools/create_ui_gallery.py build/ui-snapshots/png")


env.AddPostAction("$PROGPATH", run_headless_ui)
env.AlwaysBuild(env.subst("$PROGPATH"))
