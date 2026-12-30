-- SPDX-License-Identifier: GPL-3.0-or-later

local directory, sys_deleted

local function open(initial_directory, deleted)
  directory, sys_deleted = initial_directory, deleted
  return nil
end

local function compose()
  return directory
end

local function handle()
  return sys_deleted
end

return { open = open, compose = compose, handle = handle }
