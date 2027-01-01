-- SPDX-License-Identifier: GPL-3.0-or-later

local function run(owner, name, payload, deadline, opening_date)
  if owner == "hacker-elite" then
    if name == "membership-fee" then
      host.require_membership_data()
    elseif name == "loan-interest" then
      assert(payload == "", "Unexpected opening event payload")
      assert(deadline == host.prepared_interest_deadline(), "Opening interest must keep its prepared deadline")
      return nil
    end
  end
  assert(deadline >= opening_date, "Opening event deadline precedes the session")
  return nil
end

return {run = run}
