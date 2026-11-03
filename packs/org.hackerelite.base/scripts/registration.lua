local prefix = "org.hackerelite.base:registration."
local placeholder
local forbidden = { [":"]=true, ["/"]=true, ["\\"]=true, ["?"]=true,
  ["."]=true, [","]=true, ['"']=true, ["<"]=true, [">"]=true, ["|"]=true, ["*"]=true }
local function invalid_name(name)
  for i = 1, #name do
    if forbidden[name:sub(i, i)] then return true end
  end
  return false
end
local function message(id)
  host.show_message(prefix .. "error.title", prefix .. "error." .. id)
end
return {
  start = function()
    placeholder = host.text(prefix .. "name.placeholder")
    host.present(prefix .. "title", prefix .. "subtitle", prefix .. "body", prefix .. "done", prefix .. "done-tooltip")
    host.field(0, prefix .. "name.label", prefix .. "name.tooltip", prefix .. "name.input-tooltip", placeholder)
    host.field(1, prefix .. "password.label", prefix .. "password.tooltip", prefix .. "password.input-tooltip", "")
    host.field(2, prefix .. "confirmation.label", prefix .. "confirmation.tooltip", prefix .. "confirmation.input-tooltip", "")
    return nil
  end,
  submit = function(name, password, confirmation)
    name = host.prefix(name, 63)
    password = host.prefix(password, 32)
    confirmation = host.prefix(confirmation, 32)
    if host.already_registered() then message("registered")
    elseif name == host.prefix(placeholder, 63) then message("username")
    elseif invalid_name(name) then message("characters")
    elseif name == "admin" or name == "readwrite" or name == "readonly" then message("reserved")
    elseif password == "" then message("password")
    elseif password ~= confirmation then message("mismatch")
    else
      local status = host.check_name(name)
      if status == "available" then host.accept(name, password)
      elseif status == "invalid_name" then message("invalid-name")
      elseif status == "duplicate" then message("duplicate")
      else message("io") end
    end
    return nil
  end
}
