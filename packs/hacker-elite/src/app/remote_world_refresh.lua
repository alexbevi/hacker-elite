-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(personal_mail, remote_view, file_server, logs)
  if personal_mail then return "personal-mail" end
  if remote_view then return "remote-view" end
  if file_server then return "file-server" end
  if logs then return "logs" end
  return ""
end

local function empty()
  return ""
end

return {open = empty, compose = empty, handle = handle}
