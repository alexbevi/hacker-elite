-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("mounted_lans_before_plot_companies", "hacker-elite:session.late-world-opening", "")
  return nil
end

local function mounted_lans_before_plot_companies()
  host.expect_call("import_mounted_lans")
  host.expect_call("create_plot_companies")
  host.expect_call("prepare_log_banks")
  host.prepare()
  return nil
end

return {cases = cases, mounted_lans_before_plot_companies = mounted_lans_before_plot_companies}
