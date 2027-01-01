-- SPDX-License-Identifier: GPL-3.0-or-later

local function check_cadence(processed)
  local period = 30 * 24 * 60 * 60
  assert(host.event_date("interest-event", "pulse") == processed - 1 + period)
  local monthly = host.event_date("hacker-elite", "loan-interest")
  assert(monthly > processed and monthly < processed - 1 + period)
end

local function check(loan, producer, subject, posted)
  assert(loan == 3156, "The selected rule did not add five credits to the restored loan")
  assert(producer == "org.example.loan-interest:interest", "The notice lost its selected behavior authority")
  assert(subject == "org.example.loan-interest:interest.subject")
  check_cadence(posted)
  return nil
end

local function check_deferred(loan, producer, subject, posted, processed)
  assert(loan == 3151, "Account admission changed the principal during deferral")
  assert(posted < processed and producer == "hacker-elite:bank.loan-interest"
         and subject == "hacker-elite:loan-interest.subject", "Deferral replaced the previous interest notice")
  check_cadence(processed)
  return nil
end

return { check = check, check_deferred = check_deferred }
