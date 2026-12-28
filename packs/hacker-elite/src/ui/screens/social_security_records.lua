-- SPDX-License-Identifier: GPL-3.0-or-later
local records = (...).person_records

return records.create("social-security", "ss_", "OK 17 -1", {
    {role = "number", control = "num", caption = "record.number", y = 185, height = 15},
    {role = "date-of-birth", control = "dob", caption = "record.date-of-birth", y = 225, height = 15},
    {role = "marital-status", control = "marital", caption = "record.marital-status", y = 265, height = 15},
    {role = "personal-status", control = "personal", caption = "record.personal-status", y = 305, height = 15},
})
