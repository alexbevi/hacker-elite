-- SPDX-License-Identifier: GPL-3.0-or-later
local scene = (...).connection
local status = scene.status("firsttimeloading_text")
local steps = { keypad = scene.prepare_dialler }

function steps.start()
    status.place()
    scene.cache("newmail", "ringout", "phonepickup")
    return scene.after(2000, "connecting")
end

function steps.connecting()
    status.reveal("hacker-elite:onboarding.loading.connecting", 1500)
    return scene.after(1500, "localhost")
end

function steps.localhost(mac)
    scene.localhost(mac)
    return scene.after(800, "arrival")
end

function steps.arrival()
    scene.server(690)
    scene.lock(650)
    host.move("start_target", 490, 320, 500)
    scene.move_lock(450)
    host.play("newmail.wav", 25)
    return scene.after(800, "keypad")
end

function steps.acknowledge()
    status.reveal("hacker-elite:onboarding.loading.acknowledging", 800)
    host.play("ringout.wav", 25)
    return scene.after(900, "complete")
end

function steps.complete()
    host.play("phonepickup.wav", 25)
    host.finish()
    return ""
end

return scene.sequence(steps, "234.773.0.666")
