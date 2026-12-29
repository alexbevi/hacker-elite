-- SPDX-License-Identifier: GPL-3.0-or-later

local function check_deadline(date, deadline, queued, known)
  local expected = known and date - 1 or date + 60
  assert(deadline == expected, "Opening changed a saved deadline or ignored the selected initial rule")
  assert(queued == expected, "The queue did not retain the prepared deadline")
  return nil
end

return { check_deadline = check_deadline }
