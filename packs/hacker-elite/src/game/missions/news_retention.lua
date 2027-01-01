-- SPDX-License-Identifier: GPL-3.0-or-later
local function expire(cutoff, keep_first)
  for index = host.news_count(), keep_first and 2 or 1, -1 do
    if host.news_date(index) < cutoff then
      host.remove_news(index)
    end
  end
  return nil
end

return {expire = expire}
