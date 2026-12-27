-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("menu_handoff_keeps_registration_and_route_pending", "hacker-elite:session.opening-finalization", "")
  host.test("checkpoint_finishes_before_boot", "hacker-elite:session.opening-finalization", "")
  host.test("checkpoint_without_pending_account", "hacker-elite:session.opening-finalization", "")
  return nil
end

local function menu_handoff_keeps_registration_and_route_pending()
  host.expect_call("warm_up")
  host.finish(false, false, false, true)
  return nil
end

local function checkpoint_finishes_before_boot()
  host.expect_call("warm_up")
  host.expect_call("check_first_sweep")
  host.expect_call("register_player")
  host.expect_call("place_selected_gateway")
  host.expect_call("close_opening_route")
  host.finish(true, true, true, true)
  return nil
end

local function checkpoint_without_pending_account()
  host.expect_call("warm_up")
  host.expect_call("register_player")
  host.finish(true, false, false, false)
  return nil
end

return {
  cases = cases,
  menu_handoff_keeps_registration_and_route_pending = menu_handoff_keeps_registration_and_route_pending,
  checkpoint_finishes_before_boot = checkpoint_finishes_before_boot,
  checkpoint_without_pending_account = checkpoint_without_pending_account,
}
