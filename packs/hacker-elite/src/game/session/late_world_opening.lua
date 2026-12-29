-- SPDX-License-Identifier: GPL-3.0-or-later

local function prepare()
  host.import_mounted_lans()
  host.create_plot_companies()
  host.prepare_log_banks()
  return nil
end

return {prepare = prepare}
