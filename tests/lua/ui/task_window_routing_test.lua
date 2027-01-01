-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("presenter", "hacker-elite:task-window-presenter", "")
  host.test("presenter_binding", "hacker-elite:task-window-presenter-binding", "")
  host.test("legacy_canvas_aliases", "hacker-elite:task-window-presenter-compatibility", "")
  host.test("registration", "hacker-elite:task-window-registration", "")
  host.test("route", "hacker-elite:entry", "")
  host.test("windows", "hacker-elite:task-window-routing", "")
  host.test("foreground", "hacker-elite:task-window-routing", "")
  host.test("devices", "hacker-elite:task-window-routing", "")
  return nil
end

local function presenter_binding()
  for kind, adapter in pairs({
    ["file-copier"] = "file-tool", ["log-modifier"] = "file-tool", defrag = "file-tool",
    ["motion-sensor"] = "canvas-task", ["self-destruct"] = "canvas-task",
    ["trace-tracker"] = "canvas-task",
    ["ip-lookup"] = "canvas-task", ["agent-directory"] = "canvas-task", ["revelation-tracker"] = "canvas-task",
  }) do
    local gateway = kind == "motion-sensor" or kind == "self-destruct"
    local capability = gateway and "gateway.device" or kind
    host.expect_strings("command", adapter, capability)
    host.task_window_presenter_binding(kind, kind, "attach", false)
    host.expect_strings("command", adapter, capability)
    host.task_window_presenter_binding(kind, adapter, "reopen", true)
    if gateway then
      host.expect_strings("command", "canvas-task", "gateway.device")
      host.task_window_presenter_binding(kind, "gateway-device", "reopen", true)
    end
  end
  return nil
end

local function legacy_canvas_aliases()
  local normalize = host.task_window_presenter_compatibility
  assert(normalize("motion-sensor", "gateway-device") == "canvas-task")
  assert(normalize("self-destruct", "gateway-device") == "canvas-task")
  assert(normalize("ip-lookup", "ip-lookup") == "canvas-task")
  assert(normalize("agent-directory", "gateway-device") == "gateway-device")
  assert(normalize("log-modifier", "log-modifier") == "log-modifier")
  return nil
end

local function presenter()
  local select_presenter = host.task_window_presenter
  for _, kind in ipairs({"file-copier", "file-deleter", "defrag", "decrypter",
                         "log-deleter", "log-undeleter", "log-modifier"}) do
    assert(select_presenter("Tool", "attach", false, kind) == "file-tool")
  end
  for _, kind in ipairs({"agent-directory", "revelation-tracker", "ip-lookup", "trace-tracker",
                         "motion-sensor", "self-destruct"}) do
    assert(select_presenter("Tool", "reopen", true, kind) == "canvas-task")
  end
  assert(select_presenter("Unknown", "launch", false, "") == "")
  return nil
end

local function registration()
  local resolve = host.task_window_registration
  for _, kind in ipairs({"file-copier", "file-deleter", "defrag", "decrypter",
                         "log-deleter", "log-undeleter", "log-modifier"}) do
    assert(resolve(kind) == "hacker-elite:" .. kind .. "-window")
  end
  assert(resolve("ip-lookup") == "hacker-elite:ip-lookup-window")
  assert(resolve("motion-sensor") == "hacker-elite:motion-sensor-window")
  assert(resolve("self-destruct") == "hacker-elite:gateway-confirmation-window")
  assert(resolve("unknown") == "")
  return nil
end

local function route()
  assert(host.lookup("desktop.task-window") == "hacker-elite:task-window-routing")
  assert(host.collection() == "" and host.snapshot() == "" and host.parent() == "")
  return nil
end

local function expect(capability, phase, visible, action, target)
  if action == "show" then host.stub_text("registered_view", target) end
  assert(host.handle_with_bindings(capability, phase, visible) == capability)
  assert(host.command() == action and host.argument() == target)
end

local function windows()
  expect("file-copier", "launch", false, "show", "hacker-elite:file-copier-window")
  expect("defrag", "reopen", false, "show", "hacker-elite:defrag-window")
  expect("agent-directory", "reopen", true, "raise", "")
  expect("revelation-tracker", "launch", false, "show", "hacker-elite:revelation-tracker-window")
  expect("file-deleter", "reopen", true, "", "")
  expect("ip-lookup", "launch", false, "show", "hacker-elite:ip-lookup-window")
  expect("ip-lookup", "reopen", true, "raise", "")
  expect("voice-analyser", "launch", false, "show", "hacker-elite:voice-analyser-window")
  expect("voice-analyser", "reopen", true, "raise", "")
  expect("voice-analyser", "focus", true, "select", "")
  expect("voice-analyser", "close", true, "close", "")
  expect("trace-tracker", "launch", false, "show", "hacker-elite:trace-tracker-window")
  expect("trace-tracker", "reopen", true, "", "")
  expect("log-modifier", "launch", false, "show", "hacker-elite:log-modifier-window")
  expect("tutorial", "reopen", false, "show", "hacker-elite:tutorial-window")
  expect("tutorial", "focus", true, "select", "")
  expect("tutorial", "close", true, "close", "")
  expect("decypher", "reopen", false, "show", "hacker-elite:decypher-window")
  expect("decrypter", "launch", false, "show", "hacker-elite:decrypter-window")
  expect("log-deleter", "launch", false, "show", "hacker-elite:log-deleter-window")
  expect("log-undeleter", "launch", false, "show", "hacker-elite:log-undeleter-window")
  expect("password-breaker", "launch", false, "show", "hacker-elite:password-panel")
  expect("progress-tool", "launch", false, "show", "hacker-elite:progress-tool-window")
  expect("security-bypass", "launch", false, "show", "hacker-elite:security-bypass-window")
  expect("security-bypass", "focus", true, "select-and-raise", "")
  expect("security-bypass", "focus", false, "", "")
  expect("security-bypass", "close", true, "close", "")
  expect("gateway.device", "close", true, "close", "")
  expect("revelation-tracker", "focus", true, "select", "")
  expect("revelation-tracker", "close", true, "close", "")
  expect("revelation-tracker", "focus", false, "", "")
  expect("revelation-tracker", "close", false, "", "")
  expect("revelation-tracker", "unknown", false, "", "")
  return nil
end

local function foreground()
  local function expect_raise(capability, visible, following, running, raises)
    assert(host.handle_with_flags(capability, "foreground", visible, following, running) == capability)
    assert(host.command() == (raises and "raise" or "") and host.argument() == "")
  end
  for _, capability in ipairs({"tutorial", "revelation-tracker", "file-copier", "file-deleter", "defrag",
                               "decrypter", "log-deleter", "log-undeleter", "log-modifier"}) do
    expect_raise(capability, true, false, false, true)
  end
  expect_raise("voice-analyser", true, true, true, true)
  expect_raise("voice-analyser", true, true, false, false)
  expect_raise("voice-analyser", true, false, true, false)
  expect_raise("trace-tracker", true, false, true, false)
  expect_raise("tutorial", false, false, true, false)
  assert(host.handle_with_kind("custom.copier", "foreground", true, false, false, "file-copier") == "custom.copier")
  assert(host.command() == "" and host.argument() == "")
  return nil
end

local function devices()
  local function expect_route(kind, phase, visible, action, target)
    if action == "show" then host.stub_text("registered_view", target) end
    assert(host.handle_with_kind("gateway.device", phase, visible, false, false, kind) == "gateway.device")
    assert(host.command() == action and host.argument() == target)
  end
  for kind, target in pairs({
    ["motion-sensor"] = "hacker-elite:motion-sensor-window",
    ["self-destruct"] = "hacker-elite:gateway-confirmation-window",
  }) do
    expect_route(kind, "launch", false, "show", target)
    expect_route(kind, "reopen", false, "show", target)
    expect_route(kind, "reopen", true, "raise", "")
  end
  return nil
end

return {
  cases = cases, presenter = presenter, presenter_binding = presenter_binding, legacy_canvas_aliases = legacy_canvas_aliases,
  registration = registration, route = route,
  windows = windows, foreground = foreground, devices = devices,
}
