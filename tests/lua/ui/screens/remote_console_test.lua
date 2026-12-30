-- SPDX-License-Identifier: GPL-3.0-or-later
local key = "hacker-elite:remote.console."

local function cases()
  for _, name in ipairs({ "parser", "directory", "system", "shutdown", "program_admission", "program_feedback" }) do
    host.test(name, "hacker-elite:remote-console", "")
  end
  return nil
end

local function message(name, delay)
  host.expect_message(key .. name, name)
  host.expect_queue("text", name, delay or 0)
end

local function submit(input, command, value)
  host.expect_queue("echo", input, 0)
  host.expect_queue(command, value or "", 0)
  message("blank")
  host.expect_text("prompt", "usr:>")
  assert(host.dispatch("usr", "submit", "usr:>" .. input, false) == "usr")
end

local function parser()
  submit("irrelevantHELPdir", "help")
  submit("x cd usr", "cd", "d usr")
  submit("RUN PROBE>one", "run", "probe>one")
  submit("shutdown EXIT disconnect", "exit")
  submit("worddir", "dir")

  host.expect_queue("text", "delete", 0)
  message("unknown-command")
  message("blank")
  host.expect_text("prompt", "/:>")
  assert(host.dispatch(host.open(), "submit", "delete", false) == "/")
  return nil
end

local function directory()
  host.expect_text("prompt", "log:>")
  assert(host.dispatch("/", "cd", "log", false) == "log")
  host.expect_message(key .. "unknown-directory", "unknown")
  host.expect_text("append", "unknown")
  host.expect_text("prompt", "log:>")
  assert(host.dispatch("log", "cd", "invalid", false) == "log")
  host.expect_text("prompt", "/:>")
  assert(host.dispatch("log", "cd", "..", false) == "/")
  return nil
end

local function system()
  host.expect_command_result("console.delete", "", "proxy")
  message("proxy")
  assert(host.dispatch("sys", "delete", "", false) == "sys")

  host.expect_command_result("console.delete", "", "ready-format")
  message("delete.boot")
  message("delete.kernel", 5000)
  message("delete.os", 5000)
  host.expect_queue("erase", "sys", 5000)
  host.expect_queue("erase", "usr", 0)
  assert(host.dispatch("sys", "delete", "", false) == "sys")

  host.expect_bool_state(true)
  assert(host.dispatch("sys", "erase", "sys", false) == "sys")

  host.expect_command_result("console.erase", "usr", "applied")
  assert(host.dispatch("sys", "erase", "usr", true) == "sys")

  message("empty")
  assert(host.dispatch("sys", "dir", "", true) == "sys")
  return nil
end

local function shutdown()
  host.expect_command_result("console.shutdown", "", "kernel-missing")
  message("shutdown.start", 500)
  message("shutdown.complete", 500)
  message("shutdown.reboot", 2000)
  message("shutdown.kernel", 4000)
  message("shutdown.failed", 5000)
  message("shutdown.disconnect", 2000)
  host.expect_queue("disconnect", "", 3000)
  assert(host.dispatch("/", "shutdown", "", true) == "/")
  return nil
end

local function program_admission()
  host.stub_key_count("extent", "files", 4)
  host.stub_key_index_flag("present", "files", 1, false)
  host.stub_key_index_flag("present", "files", 2, true)
  host.stub_key_index_flag("present", "files", 3, true)
  host.stub_key_index_flag("present", "files", 4, true)
  host.stub_index_text("file_name", 2, "different")
  host.stub_index_text("file_name", 3, "FiXtUrE")
  host.stub_index_text("file_name", 4, "fixture")
  host.stub_index_field_integer("file_number", 3, "type", 2)
  host.stub_index_field_integer("file_number", 4, "type", 2)
  host.expect_command_result("console.run-file", "3", "applied")
  assert(host.dispatch("usr", "execute", "fixture", false) == "usr")
  return nil
end

local function program_feedback()
  host.stub_key_count("extent", "files", 1)
  host.stub_key_index_flag("present", "files", 1, true)
  host.stub_index_text("file_name", 1, "FiXtUrE")
  host.stub_index_field_integer("file_number", 1, "type", 2)
  host.expect_command_result("console.run-file", "1", "faith-succeeded")
  message("faith.success")
  message("faith.cleared")
  assert(host.dispatch("usr", "execute", "fixture", false) == "usr")

  host.expect_command_result("console.run-file", "1", "faith-failed")
  message("faith.failure")
  message("faith.active")
  assert(host.dispatch("usr", "execute", "fixture", false) == "usr")

  host.expect_command_result("console.run-file", "1", "tracer-installed")
  message("tracer.concealing", 1000)
  message("tracer.installed")
  message("tracer.hidden")
  message("tracer.listening")
  assert(host.dispatch("usr", "execute", "fixture", false) == "usr")

  for _, outcome in ipairs({"applied", "declined", "disconnected"}) do
    host.expect_command_result("console.run-file", "1", outcome)
    assert(host.dispatch("usr", "execute", "fixture", false) == "usr")
  end
  return nil
end

return {
  cases = cases, parser = parser, directory = directory, system = system,
  shutdown = shutdown, program_admission = program_admission, program_feedback = program_feedback,
}
