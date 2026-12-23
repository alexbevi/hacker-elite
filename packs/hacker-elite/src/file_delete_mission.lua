-- SPDX-License-Identifier: GPL-3.0-or-later
return {
  evaluate = function(recipient, body, contact, description, filename, bank_known, file_present,
      target, target_known, news_known)
    if recipient ~= contact or not host.contains(body, description) then return "unmatched" end
    if filename == "ALL" then
      if not target_known or not news_known then return "unsupported" end
      for i = 0, host.news_count() - 1 do
        local kind = host.news_type(i)
        if (kind == 3 or kind == 6) and host.news_target(i) == target then return "completed" end
      end
      return "awaiting-news"
    end
    if not bank_known then return "unsupported" end
    if file_present then return "file-present" end
    return "completed"
  end,
}
