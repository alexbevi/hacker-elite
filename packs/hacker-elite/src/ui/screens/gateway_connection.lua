-- SPDX-License-Identifier: GPL-3.0-or-later
local scene = (...).connection
local status = scene.status("gatewayconnecting_text")
local steps = {}

function steps.start(mac)
    status.place()
    scene.cache("newmailreverse", "newmail")
    host.preload_image("start/gateway.tif")
    scene.prepare_dialler()
    scene.server(490)
    scene.localhost(mac)
    scene.lock(450)
    scene.join()
    return scene.after(800, "disconnect")
end

function steps.disconnect()
    host.remove("start_link")
    return scene.after(600, "depart")
end

function steps.depart()
    local lock = host.bound("start_lock", "x")
    host.move("start_target", 690, 320, 500)
    scene.move_lock(650, lock + 200)
    host.play("newmailreverse.wav", 25)
    status.reveal("hacker-elite:gateway.connection.establishing", 600)
    return scene.after(1000, "arrival")
end

function steps.arrival()
    local x = host.bound("start_target", "x")
    if x < 640 then return steps.depart() end
    if x == 640 then return "" end
    host.remove("start_target")
    host.image("start_target2", "start/gateway.tif", 706, 320, 64, 80)
    host.send_back("start_target2")
    host.move("start_target2", 506, 320, 500)
    scene.move_lock(450)
    host.play("newmail.wav", 25)
    return scene.after(1000, "keypad")
end

function steps.acknowledge()
    status.reveal("hacker-elite:gateway.connection.acknowledging", 700)
    return scene.after(3500, "complete")
end

function steps.complete()
    host.finish()
    return ""
end

return scene.sequence(steps, "127.0.0.1")
