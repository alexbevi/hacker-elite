-- SPDX-License-Identifier: GPL-3.0-or-later
local function finalize(prepare_remote_files, prepare_starter_contacts)
  if prepare_remote_files then host.prepare_files() end
  host.prepare_mail()
  host.prepare_board()
  host.prepare_interest()
  if prepare_starter_contacts then host.prepare_contacts() end
  return nil
end

return { finalize = finalize }
