Import("env")


def run_headless_ui(source, target, env):
    program = env.subst("$PROGPATH")
    return env.Execute('"{}" build/ui-snapshots'.format(program))


env.AddPostAction("$PROGPATH", run_headless_ui)
env.AlwaysBuild(env.subst("$PROGPATH"))
