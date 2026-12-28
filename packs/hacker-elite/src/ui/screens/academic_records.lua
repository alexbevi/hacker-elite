-- SPDX-License-Identifier: GPL-3.0-or-later
local records = (...).person_records

return records.create("academic", "academic_", "OK 16 -1", {
    {role = "college", control = "collegequals", caption = "record.college", y = 165, height = 105},
    {role = "university", control = "uniquals", caption = "record.university", y = 285, height = 30},
    {role = "other", control = "otherquals", caption = "record.other", y = 340, height = 30},
})
