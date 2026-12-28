-- SPDX-License-Identifier: GPL-3.0-or-later

local function prepare()
  host.launch("Revelation", "revelation")
  return nil
end

return {prepare = prepare}
