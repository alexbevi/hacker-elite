-- SPDX-License-Identifier: GPL-3.0-or-later

local function check(kind, size, growth, alignment, quote, mailbox_targetable)
  assert(kind == 2 and size == 20 and growth == 10, "The factory changed the fixed site's birth facts")
  assert(alignment == 6, "The fixed site did not use its selected factory")
  assert(quote > 0 and not mailbox_targetable, "The factory omitted stock or exposed the mailbox")
  return nil
end

return {check = check}
