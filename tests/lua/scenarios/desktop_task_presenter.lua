-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.scenario("presenter_registered", "en", "presenter-registered", "", "", 12345, false)
  host.scenario("presenter_reopen", "en", "", "", "presenter-reopen", 12345, false)
  host.scenario("presenter_attach", "en", "presenter-attach", "", "", 12345, false)
  host.scenario("presenter_attachment_reload", "en", "", "", "task-attachment-development", 12345, false)
  host.scenario("presenter_capability", "en", "presenter-capability", "", "", 12345, false)
  host.scenario("presenter_file_alias", "en", "presenter-file-alias", "", "", 12345, false)
  host.scenario("presenter_file_attach_alias", "en", "presenter-file-attach-alias", "", "", 12345, false)
  host.scenario("presenter_post_input_reload", "en", "presenter-file-attach-alias", "", "post-input-development", 12345, false)
  host.scenario("presenter_input_preparation_reload", "en", "", "", "post-input-development", 12345, false)
  host.scenario("presenter_early_services_reload", "en", "presenter-file-attach-alias", "", "early-services-development", 12345, false)
  host.scenario("presenter_early_services_recovery", "en", "presenter-file-attach-alias", "early-services-recovery-fixture", "", 12345, false)
  host.scenario("presenter_actions", "en", "presenter-actions", "", "", 12345, false)
  host.scenario("presenter_invalid", "en", "presenter-invalid", "", "", 12345, false)
  host.scenario("presenter_invalid_role", "en", "presenter-invalid-role", "", "", 12345, false)
  host.scenario("presenter_no_role", "en", "presenter-no-role", "", "", 12345, false)
  host.scenario("presenter_invalid_reopen", "en", "presenter-invalid-reopen", "", "", 12345, false)
  return nil
end

local function click(id)
  host.mouse(id, false)
end

local function launch(program, category)
  click("hud_software")
  host.tick(600)
  host.point_at(category)
  host.tick(600)
  local row = host.find_control("hud_software ", program)
  assert(row ~= "", "The device driver is absent from Software")
  click(row)
end

local function reopen()
  host.activate("svb_priority 0")
  host.point_at("hud_sendmail")
end

local function launch_file_copier()
  local program = "File_Copier"
  host.install(program, 1)
  launch(program, "hud_swmenu 1")
  local task = host.instance(program)
  assert(task > 0, host.diagnostic())
  return task, "filecopier_title " .. task
end

local function file_alias(attach)
  local task, title = launch_file_copier()
  assert(host.exists(title) == not attach, host.diagnostic())
  if attach then click("okbutton 0 0 127.0.0.1") end
  local window = host.control(title)
  reopen()
  assert(host.control(title) == window and host.instance("File_Copier") == task and host.diagnostic() == "")
  click("filecopier_close " .. task)
  host.tick(1)
  assert(host.instance("File_Copier") == 0 and not host.exists(title))
  return nil
end

local function post_input_reload()
  local task, title = launch_file_copier()
  local link = "linksscreen_link 0"
  local gateway = "okbutton 0 0 127.0.0.1"
  host.write_lua_source("input_followup", [[
    return {order = function()
      return "tutorial-pointer composer-focus task-views consume-actions revelation-release report-errors"
    end}
  ]])

  host.activate(gateway)
  assert(not host.exists(link) and not host.exists(title))
  host.key("Shift+Alt+F5", false)
  assert(not host.modal() and host.diagnostic() == "")
  assert(not host.exists(link) and not host.exists(title), "The shortcut delivered pending actions or task views")

  host.point_at("hud_sendmail")
  assert(host.exists(link), "Fallback input did not publish the Links request")
  assert(not host.exists(title), "Task views ran after the Links request")
  host.point_at("hud_sendmail")
  assert(host.exists(title) and host.instance("File_Copier") == task and host.diagnostic() == "")
  return nil
end

local function input_preparation_reload()
  click("okbutton 0 0 127.0.0.1")
  local task, title = launch_file_copier()
  assert(host.exists(title), host.diagnostic())
  local window = host.control(title)

  local body = "sendmail_body box"
  click("hud_sendmail")
  host.interact("hover", body)
  host.text_input("before")
  assert(host.caption(body) == "before")
  local editor = host.control(body)

  host.write_lua_source("input_preparation", [[
    return {order = function()
      return "file-tools local-pane hud-header decypher-panels voice-analysers notifications compact-map "
        .. "public-service lan-navigation expanded-map links-page software-launcher gateway-layout"
    end}
  ]])
  host.key("Shift+Alt+F5", false)
  assert(not host.modal() and host.diagnostic() == "")
  assert(host.control(title) == window and host.control(body) == editor)
  host.interact("hover", body)
  host.text_input(" after")
  assert(host.caption(body) == "before after")

  host.write_lua_source("input_preparation", [[
    return {order = function()
      return "local-pane hud-header decypher-panels voice-analysers notifications compact-map "
        .. "public-service lan-navigation expanded-map links-page software-launcher gateway-layout"
    end}
  ]])
  host.key("Shift+Alt+F5", false)
  local diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, "desktop-input-preparation")
    and host.contains(diagnostic, "omitted operations"), diagnostic)
  host.dismiss()
  assert(host.control(title) == window and host.control(body) == editor)
  host.interact("hover", body)
  host.text_input(" rollback")
  assert(host.caption(body) == "before after rollback")

  click("hud_sendmail")
  click("filecopier_close " .. task)
  host.tick(1)
  assert(host.instance("File_Copier") == 0 and not host.exists(title), host.diagnostic())
  return nil
end

local function prepare_early_services()
  host.install("IP_Probe", 10)
  local probe = host.run_software("IP_Probe", 1)
  assert(probe > 0)
  host.tick(1)
  reopen()
  local field = "ipprobe_display " .. probe
  assert(host.exists(field))
  local task, title = launch_file_copier()
  local link = "linksscreen_link 0"
  assert(not host.exists(link) and not host.exists(title))
  return field, task, title, link
end

local function check_early_service_order(field, task, title, link)
  host.interact("hover", field)
  host.text_input("sample address")
  local before = host.caption(field)
  assert(before:sub(-14) == "sample address")
  host.activate("okbutton 0 0 127.0.0.1")
  assert(not host.exists(link))
  host.key("Return", false)
  assert(host.caption(field) == before .. "\n", "The IP Lookup window did not accept the early event")
  assert(host.exists(link), "The accepted event did not publish the pending Links action")
  assert(not host.exists(title), "Task views ran after action consumption or during fallback")
  host.point_at("hud_sendmail")
  assert(host.exists(title) and host.instance("File_Copier") == task and host.diagnostic() == "")
  return nil
end

local function early_services_recovery()
  local diagnostic = host.diagnostic()
  assert(host.contains(diagnostic, "Invalid Desktop early input service order"), diagnostic)
  return check_early_service_order(prepare_early_services())
end

local function early_services_reload()
  assert(host.diagnostic() == "")
  local field, task, title, link = prepare_early_services()

  host.write_lua_source("layout", [[
    return {order = function(route)
      if route == "ip-lookup" then return "task-views consume-actions report-errors" end
      return "consume-actions report-errors"
    end}
  ]])
  host.key("Shift+Alt+F5", false)
  assert(not host.modal() and host.diagnostic() == "")

  host.write_lua_source("layout", [[
    return {order = function(route)
      if route == "password" then return "consume-actions consume-actions" end
      return "consume-actions report-errors task-views"
    end}
  ]])
  host.key("Shift+Alt+F5", false)
  local diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, "desktop-early-input-services"), diagnostic)
  host.dismiss()

  return check_early_service_order(field, task, title, link)
end

local function window_actions()
  click("okbutton 0 0 127.0.0.1")
  local task, title = launch_file_copier()
  host.install("IP_Probe", 10)
  local other = host.run_software("IP_Probe", 1)
  assert(other > 0 and task ~= other)
  host.select_task(other)
  host.tick(1)
  host.activate("svb_priority 1")
  host.point_at("hud_sendmail")
  local window, probe = host.control(title), "ipprobe_display " .. other
  assert(host.control_above(probe, title), "The probe did not start above the copier")

  host.activate("filecopier_border " .. task)
  host.tick(1)
  assert(host.control_above(title, probe), "The selected focus policy did not raise the window")
  assert(host.selected_task() == other and host.control(title) == window and host.diagnostic() == "",
    "A raise-only focus request changed selection or replaced the window")

  reopen()
  assert(host.selected_task() == task and host.control(title) == window, host.diagnostic())
  host.activate("filecopier_close " .. task)
  host.tick(1)
  local diagnostic = host.diagnostic()
  assert(host.contains(diagnostic, "Incompatible task window action"), diagnostic)
  assert(host.instance("File_Copier") == task and host.control(title) == window and host.selected_task() == task)
  return nil
end

local function attachment_reload()
  host.install("IP_Lookup", 1)
  local task = host.run_software("IP_Lookup", 1)
  local title = "iplookup_close " .. task
  host.tick(1)
  assert(task > 0 and not host.exists(title))

  host.write_lua_source("lifecycle", "return {admit = function() return true end}")
  host.write_lua_source("selection", [[
    local attach = assert(host.attach_task)
    return {select = function(count)
      for i = 1, count do
        if host.task_kind(i) ~= "" and not host.task_visible(i) then attach(i) end
      end
      return nil
    end}
  ]])
  host.write_lua_source("layout", "return {}")
  host.key("Shift+Alt+F5", false)
  local diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, "desktop-task-view-attachment"), diagnostic)
  host.dismiss()
  host.tick(1)
  assert(not host.exists(title), "Rejected reload admitted the pending task")

  host.write_lua_source("layout", [[
    return {attach = function(kind)
      return kind == "links" and "attach" or "keep"
    end}
  ]])
  host.key("Shift+Alt+F5", false)
  assert(not host.modal() and not host.exists(title), host.diagnostic())
  host.tick(1)
  assert(host.exists(title) and host.instance("IP_Lookup") == task, host.diagnostic())
  local window = host.control(title)

  host.write_lua_source("selection", "return {}")
  host.key("Shift+Alt+F5", false)
  diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, "desktop-task-attachment-selection"), diagnostic)
  host.dismiss()
  local lookup = host.run_software("IP_Lookup", 1)
  local lookup_close = "iplookup_close " .. lookup
  host.tick(1)
  assert(lookup > 0 and not host.exists(lookup_close))
  click("okbutton 0 0 127.0.0.1")
  host.tick(1)
  assert(host.exists(lookup_close), "Accepted handoff and selection were lost after a rejected reload")
  assert(host.control(title) == window and host.instance("IP_Lookup") == task)
  return nil
end

local function run(name)
  if name == "presenter_actions" then return window_actions() end
  if name == "presenter_attachment_reload" then return attachment_reload() end
  if name == "presenter_input_preparation_reload" then return input_preparation_reload() end
  if name == "presenter_early_services_reload" then return early_services_reload() end
  if name == "presenter_early_services_recovery" then return early_services_recovery() end
  if name == "presenter_post_input_reload" then return post_input_reload() end
  if name == "presenter_file_alias" then return file_alias(false) end
  if name == "presenter_file_attach_alias" then return file_alias(true) end
  local program = "Motion_Sensor"
  host.install_gateway_device("Gateway Motion Sensor")
  host.install(program, 2)
  host.sounds("sounds/runsoftware.wav", -1)
  launch(program, "hud_swmenu 2")

  if name == "presenter_invalid" or name == "presenter_invalid_role" then
    local expected = name == "presenter_invalid_role" and "Invalid task window role" or "Unavailable task window presenter"
    local diagnostic = host.diagnostic()
    assert(host.contains(diagnostic, expected), diagnostic)
    assert(host.modal() and host.instance(program) == 0 and not host.exists("svb_priority 0"))
    assert(host.sounds("sounds/runsoftware.wav", -1) == 0)
    host.dismiss()
    assert(host.run_software(program, 1) > 0)
    host.tick(1)
    reopen()
    diagnostic = host.diagnostic()
    assert(host.contains(diagnostic, expected), diagnostic)
    assert(host.instance(program) > 0 and host.exists("svb_priority 0"))
    assert(not host.exists("motionsensor_main " .. host.instance(program)))
    return nil
  end

  local task = host.instance(program)
  local control = "motionsensor_main " .. task
  assert(task > 0, "Software did not launch: " .. host.diagnostic())
  if name == "presenter_no_role" then
    click("okbutton 0 0 127.0.0.1")
    reopen()
    assert(host.exists("svb_priority 0") and host.instance(program) == task)
    assert(not host.exists(control) and host.diagnostic() == "" and not host.modal())
    return nil
  end
  if name == "presenter_capability" or name == "presenter_invalid_reopen" then
    local window = host.control(control)
    local expected = name == "presenter_capability" and "Task window presenter does not match the live window"
      or "Unavailable task window presenter"
    reopen()
    local diagnostic = host.diagnostic()
    assert(host.contains(diagnostic, expected), diagnostic)
    assert(host.instance(program) == task and host.control(control) == window)
    host.tick(1)
    if host.modal() then host.dismiss() end
    host.activate(control)
    host.tick(1)
    diagnostic = host.diagnostic()
    assert(diagnostic == "", diagnostic)
    assert(not host.exists(control), "The accepted capability did not close the window")
    assert(host.instance(program) == 0, "The closed device task remained in the registry")
    return nil
  end
  assert(host.exists(control) == (name == "presenter_registered"), "Unexpected launch presentation")
  assert(host.exists("svb_priority 0"), "CPU row missing after launch")
  click("okbutton 0 0 127.0.0.1")
  assert(host.exists("linksscreen_link 0"))
  assert(host.exists(control) == (name ~= "presenter_reopen"))
  reopen()
  assert(host.instance(program) == task and host.exists(control))
  assert(host.bounds(control, "x") == 303)
  local window = host.control(control)
  reopen()
  assert(host.control(control) == window and host.diagnostic() == "" and not host.modal())
  if name == "presenter_reopen" then
    host.activate("hud_hardware")
    host.point_at(control)
    local pane = host.control("hw_title")
    host.select_manifest("presenter-reopen", "reload")
    host.key("Shift+Alt+F5", false)
    assert(not host.modal() and host.control(control) == window and host.control("hw_title") == pane, host.diagnostic())
    host.point_at(control)
    assert(host.hit_target(control) == control)
    host.key("F5", false)
    assert(host.bounds(control, "x") == 312 and host.control(control) ~= window,
      "Registered view did not reload: " .. host.diagnostic())
    assert(host.instance(program) == task and host.diagnostic() == "" and not host.modal())
    window = host.control(control)
    assert(host.control("hw_title") == pane)
    host.key("Ctrl+F5", false)
    assert(host.control("hw_title") ~= pane and host.control(control) == window and not host.modal(), host.diagnostic())

    host.write_lua_source("layout", [[
      return {select = function(_, phase, visible)
        assert(phase == "reopen" and visible)
        return "fixture-alias"
      end}
    ]])
    host.write_lua_source("binding", [[
      return {resolve = function(kind, requested)
        assert(kind == "motion-sensor" and requested == "fixture-alias")
        host.command("gateway-device", "fixture.changed")
        return nil
      end}
    ]])
    host.write_lua_source("role", 'return {resolve = function() return "" end}')
    host.key("Shift+Alt+F5", false)
    assert(not host.modal() and host.control(control) == window and host.diagnostic() == "")
    local function rejected_reopen()
      reopen()
      local diagnostic = host.diagnostic()
      assert(host.contains(diagnostic, "Task window presenter does not match the live window"), diagnostic)
      assert(host.control(control) == window and host.instance(program) == task)
      host.tick(1)
      if host.modal() then host.dismiss() end
    end
    rejected_reopen()

    host.write_lua_source("layout", 'return {select = function() return "" end}')
    host.write_lua_source("binding", "return {}")
    host.key("Shift+Alt+F5", false)
    local diagnostic = host.diagnostic()
    assert(host.modal() and host.contains(diagnostic, "task-window-presenter-binding"), diagnostic)
    host.dismiss()
    rejected_reopen()

    host.write_lua_source("layout", [[
      return {select = function() error("A task without a window role reached the presenter") end}
    ]])
    host.write_lua_source("binding", "return {resolve = function() return nil end}")
    host.key("Shift+Alt+F5", false)
    assert(not host.modal() and host.control(control) == window and host.diagnostic() == "")
    host.activate(control)
    host.tick(1)
    assert(not host.exists(control) and host.instance(program) == 0)
    local replacement = host.run_software(program, 1)
    assert(replacement > 0)
    host.tick(1)
    reopen()
    assert(not host.exists("motionsensor_main " .. replacement) and host.instance(program) == replacement)
    assert(not host.modal() and host.diagnostic() == "")
  end
  return nil
end

return {cases = cases, run = run}
