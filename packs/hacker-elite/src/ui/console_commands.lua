-- SPDX-License-Identifier: GPL-3.0-or-later
local logs = (...).log_description
local key = "hacker-elite:remote.console."
local directories = { "sys", "rec", "log", "usr", "pub" }
local keywords = { "help", "dir", "cd ", "delete", "run ", "exit", "shutdown", "disconnect" }

local function prompt(directory)
  return directory .. ":>"
end

local function message(id, delay)
  host.enqueue("text", host.format(key .. id), delay or 0)
end

local function parse(input)
  local lower = string.lower(input)
  for _, word in ipairs(keywords) do
    if host.find(lower, word) > 0 then
      -- Native arguments start at a fixed byte, even for a match later in the line.
      if word == "cd " then return "cd", string.sub(lower, 4) end
      if word == "run " then return "run", string.sub(lower, 5) end
      return word, ""
    end
  end
end

local function submit(directory, caption)
  local marker = host.find(caption, ">")
  local input = string.sub(caption, marker + 1)
  host.enqueue(marker == 0 and "text" or "echo", input, 0)

  local command, argument
  if marker > 0 then command, argument = parse(input) end
  if command then
    host.enqueue(command, argument, 0)
  else
    message("unknown-command")
  end
  message("blank")
  host.prompt(prompt(directory))
end

local function change_directory(current, name)
  if name == "." or name == ".." or name == "/" then return "/" end
  for _, directory in ipairs(directories) do
    if name == directory then return name end
  end
  host.append(host.format(key .. "unknown-directory"))
  return current
end

local function help()
  message("help.kernel")
  message("help.available")
  for _, word in ipairs({ "help", "dir", "cd", "run", "delete", "shutdown", "disconnect", "exit" }) do
    message("help." .. word)
  end
end

local function files(deleting)
  -- DELETE visits the populated count, DIR visits the whole sparse extent.
  local count = host.extent(deleting and "populated" or "files")
  if not deleting then
    if count == 0 then return message("empty") end
    message("listing.usr")
  end
  for slot = count, 1, -1 do
    if host.present("files", slot) then
      host.string_arg("name", host.file_name(slot))
      local size = host.file_number(slot, "size")
      if deleting then
        message("delete.file", size * 150)
      else
        host.integer_arg("size", size)
        message("file")
      end
    end
  end
end

local function history(deleting)
  local found = false
  for slot = host.extent("logs"), 1, -1 do
    if host.present("logs", slot) then
      if not found and not deleting then message("listing.log") end
      found = true
      local description = logs.describe(slot)
      if deleting then
        host.string_arg("description", description)
        message("delete.log", 300)
      else
        host.enqueue("text", description, 0)
      end
    end
  end
  if not found and not deleting then message("empty") end
end

local function list(directory, deleted)
  if directory == "/" then
    for _, name in ipairs(directories) do message("directory." .. name) end
  elseif directory == "sys" then
    if deleted then return message("empty") end
    message("listing.sys")
    message("file.kernel")
    message("file.os")
    message("file.boot")
  elseif directory == "usr" then
    files(false)
  elseif directory == "log" then
    history(false)
  else
    message("listing." .. directory)
    message("inaccessible")
  end
end

local function delete(directory)
  local result = host.command("console.delete", "")
  if result == "proxy" then return message("proxy") end
  if directory == "/" then return message("invalid-directory") end
  if directory == "sys" and (result == "ready" or result == "ready-format") then
    message("delete.boot")
    message("delete.kernel", 5000)
    message("delete.os", 5000)
    host.enqueue("erase", "sys", 5000)
    if result == "ready-format" then host.enqueue("erase", "usr", 0) end
    return
  end

  host.string_arg("directory", string.upper(directory))
  message("delete.directory")
  if result == "firewall" or result == "inaccessible" then return message(result) end
  if directory == "usr" then
    files(true)
  elseif directory == "log" then
    history(true)
  else
    return message("inaccessible")
  end
  message("deleted", 100)
  host.enqueue("erase", directory, 0)
end

local function shutdown()
  local result = host.command("console.shutdown", "")
  if result == "proxy" then return host.dialog(key .. "error.title", key .. "proxy") end
  message("shutdown.start", 500)
  message("shutdown.complete", 500)
  message("shutdown.reboot", 2000)
  message("shutdown.kernel", 4000)
  if result == "kernel-missing" then
    message("shutdown.failed", 5000)
    message("shutdown.disconnect", 2000)
    host.enqueue("disconnect", "", 3000)
  else
    message("shutdown.os", 2000)
    message("shutdown.user", 2000)
    message("shutdown.console", 2000)
    message("shutdown.done", 2000)
  end
end

local function lookup(name)
  for slot = 1, host.extent("files") do
    if host.present("files", slot) and string.lower(host.file_name(slot)) == name then
      return slot
    end
  end
end

local function program_slot(directory, name)
  if directory ~= "usr" then return nil, "invalid-directory" end
  local slot = lookup(name)
  if not slot then return nil, "run.missing" end
  if host.file_number(slot, "type") ~= 2 then return nil, "run.not-executable" end
  return slot
end

local function run(directory, name)
  local slot, refusal = program_slot(directory, name)
  if not slot then return message(refusal) end

  host.string_arg("name", host.file_name(slot))
  message("run.start")
  message("run.started")
  host.enqueue("execute", name, 1000)
end

local function program_feedback(result)
  if result == "tracer-installed" then
    message("tracer.concealing", 1000)
    message("tracer.installed")
    message("tracer.hidden")
    message("tracer.listening")
  elseif result == "faith-succeeded" then
    message("faith.success")
    message("faith.cleared")
  elseif result == "faith-failed" then
    message("faith.failure")
    message("faith.active")
  end
end

local function execute(directory, name)
  local slot = program_slot(directory, name)
  if slot then program_feedback(host.command("console.run-file", tostring(slot))) end
end

local function handle(directory, action, value, deleted)
  if action == "enter" then
    message("started")
    host.string_arg("name", value == "" and host.format(key .. "guest-name") or value)
    message("user")
  elseif action == "submit" then
    submit(directory, value)
  elseif action == "text" or action == "echo" then
    host.reveal(action == "echo" and prompt(directory) .. value or value, 200)
  elseif action == "cd" then
    directory = change_directory(directory, value)
    host.prompt(prompt(directory))
  elseif action == "help" then
    help()
  elseif action == "dir" then
    list(directory, deleted)
  elseif action == "delete" then
    delete(directory)
  elseif action == "erase" then
    if value == "sys" then
      host.stage_state(true)
    elseif host.command("console.erase", value) == "declined" then
      message("declined")
    end
  elseif action == "shutdown" then
    shutdown()
  elseif action == "run" then
    run(directory, value)
  elseif action == "execute" then
    execute(directory, value)
  elseif action == "exit" or action == "disconnect" then
    host.navigate(action)
  else
    error("Unknown console action")
  end
  return directory
end

return { prompt = prompt, handle = handle }
