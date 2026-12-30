-- SPDX-License-Identifier: GPL-3.0-or-later

local function play()
  local files = "menuscreentext 0 2 192.2.1.1"
  assert(host.caption("menuscreen_subtitle") == "Internal Services Main Menu")
  assert(host.exists(files) and not host.may_administer(), "Screen selection changed physical file-server authority")
  host.mouse(files, true)
  host.mouse(files, false)
  assert(host.caption("fileserverscreen_subtitle") == "File server")
  assert(not host.modal() and host.diagnostic() == "")
  return nil
end

return {play = play}
