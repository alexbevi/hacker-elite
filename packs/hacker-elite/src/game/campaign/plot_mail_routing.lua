-- SPDX-License-Identifier: GPL-3.0-or-later

local function route(recipient, contact_available)
  if contact_available then return "campaign" end
  if recipient == "internal@ARC.net" or recipient == "internal@Arunmor.net" then
    return "retain"
  end
  return "ordinary"
end

local function ordered(mail_supports_assignments, replies_support_assignments)
  return mail_supports_assignments and replies_support_assignments
end

local function legacy_claim(has_assignment, retain_recipient)
  if not has_assignment then
    return retain_recipient and "retain" or "pass"
  end
  return retain_recipient and "reply-retain" or "reply"
end

local function scope(ordered_reply, assignment, captured_objective, requested_objective)
  if not ordered_reply then return "combined" end
  if not assignment then return "contact" end
  return captured_objective == requested_objective and "assignment" or "skip"
end

return { route = route, ordered = ordered, legacy_claim = legacy_claim, scope = scope }
