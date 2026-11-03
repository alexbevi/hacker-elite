-- Initial connection scene; dialling and acknowledgement follow later.
local phase = 0
return {
  start = function()
    host.wait(2000)
    return nil
  end,
  advance = function()
    phase = phase + 1
    if phase == 1 then
      host.reveal_status("org.hackerelite.base:onboarding.loading.connecting", 1500)
      host.wait(1500)
    elseif phase == 2 then
      host.show_image("start_localhost", "local-computer", 230, 200, 64, 78)
      host.show_image("start_key", "key", 330, 220, 32, 32)
      host.show_link("start_keylink", 287, 235, 42)
      host.wait(800)
    elseif phase == 3 then
      host.show_image("start_target", "public-server", 690, 320, 100, 100)
      host.show_image("start_lock", "lock", 650, 340, 32, 32)
      host.show_link("start_locklink", 682, 355, 31)
      host.move("start_target", 490, 320, 500)
      host.move("start_lock", 450, 340, 500)
      host.move("start_locklink", 482, 355, 500)
    end
    return nil
  end
}
