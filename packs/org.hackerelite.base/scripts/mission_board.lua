-- SPDX-License-Identifier: GPL-3.0-or-later
-- Native startup generation needs companies/targets outside the current world subset.
return {
  initialize = function(next_id, date) host.bank(); return nil end,
  visible = function(rank, minimum) return rank >= minimum end,
}
