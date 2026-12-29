-- SPDX-License-Identifier: GPL-3.0-or-later

local function check(loan, producer, subject, posted)
  assert(loan == 3156, "The selected rule did not add five credits to the restored loan")
  assert(producer == "org.example.loan-interest:interest", "The notice lost its selected behavior authority")
  assert(subject == "org.example.loan-interest:interest.subject")
  local period = 30 * 24 * 60 * 60
  assert(host.event_date("interest-event", "pulse") == posted - 1 + period)
  local monthly = host.event_date("hacker-elite", "loan-interest")
  assert(monthly > posted and monthly < posted - 1 + period)
  return nil
end

return { check = check }
