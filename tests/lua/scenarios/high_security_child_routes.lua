-- SPDX-License-Identifier: GPL-3.0-or-later

local function click(id)
  host.mouse(id, true)
  host.mouse(id, false)
end

local function reload(name)
  host.manifest(name)
  host.key("F5", false)
end

local function reject(fragment, id, control)
  local diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, fragment), diagnostic)
  assert(host.control(id) == control and host.unchanged() and not host.authorized())
  host.dismiss()
end

local function run(user, code)
  local parent = "highsecurity_proceed"
  local before = host.control(parent)
  local password, voice = host.password_level(), host.voice_level()
  click(host.challenge_row(false))
  host.tick(1)
  reject("Unavailable high-security child adapter", parent, before)

  click(host.challenge_row(true))
  host.tick(1)
  local account = user ~= ""
  local field = account and "useridscreen_code" or "passwordscreen_password"
  assert(host.exists(field) and not host.exists(parent) and not host.modal(), host.diagnostic())
  assert(host.unchanged() and not host.authorized())

  local child = host.control(field)
  reload("wrong-adapter")
  reject("High-security child operation does not match its adapter", field, child)
  reload("original")
  assert(not host.modal() and host.control(field) ~= child and host.unchanged(), host.diagnostic())

  host.resume_clock()
  if account then
    click("useridscreen_name")
    host.text_input(user)
  end
  click(field)
  host.text_input(code)
  if account then click("useridscreen_proceed") end
  host.tick(1)
  assert(host.exists(parent) and not host.exists(field) and not host.modal(), host.diagnostic())
  assert(not host.authorized() and host.password_level() < password and host.voice_level() == voice)
  return nil
end

return {run = run}
