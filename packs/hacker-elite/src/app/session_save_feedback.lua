-- SPDX-License-Identifier: GPL-3.0-or-later

local autosave_body = {
  failed = "hacker-elite:session.autosave.failed",
  stopped = "hacker-elite:session.autosave.stopped",
}

local function handle(exit_failed, autosave)
  local title = "hacker-elite:ui.action.failed.title"
  if exit_failed then
    host.notice("exit", title, "hacker-elite:session.exit.failed")
  elseif autosave_body[autosave] then
    host.notice("autosave", title, autosave_body[autosave])
  end
  return nil
end

return { handle = handle }
