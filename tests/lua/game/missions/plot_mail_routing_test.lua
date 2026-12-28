-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:world.plot-mail-routing"
  host.test("contact_available", target, "")
  host.test("reserved_without_contact", target, "")
  host.test("ordinary_without_contact", target, "")
  return nil
end

local function contact_available()
  assert(host.route("employer@example.net", true) == "campaign")
  return nil
end

local function reserved_without_contact()
  assert(host.route("internal@ARC.net", false) == "retain")
  assert(host.route("internal@Arunmor.net", false) == "retain")
  return nil
end

local function ordinary_without_contact()
  assert(host.route("employer@example.net", false) == "ordinary")
  return nil
end

return {
  cases = cases,
  contact_available = contact_available,
  reserved_without_contact = reserved_without_contact,
  ordinary_without_contact = ordinary_without_contact,
}
