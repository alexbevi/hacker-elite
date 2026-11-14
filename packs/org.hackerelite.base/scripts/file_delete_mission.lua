-- SPDX-License-Identifier: GPL-3.0-or-later
return {
  evaluate = function(recipient, body, contact, description, filename, bank_known, file_present)
    if recipient ~= contact or not host.contains(body, description) then return "unmatched" end
    if filename == "ALL" or not bank_known then return "unsupported" end
    if file_present then return "file-present" end
    return "completed"
  end,
}
