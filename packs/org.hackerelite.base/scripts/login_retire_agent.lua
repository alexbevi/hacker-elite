return {
  activate = function(name)
    local prompt = host.prefix(name, 255)
    if prompt ~= "" and host.agent_exists(prompt) then
      if host.retirement_available() then
        host.show_confirmation("org.hackerelite.base:login.retire.title",
                               "org.hackerelite.base:login.retire.confirm", prompt)
      else
        host.show_message("org.hackerelite.base:ui.retirement.unavailable.title",
                          "org.hackerelite.base:ui.retirement.unavailable.body")
      end
    else
      host.show_prompt("org.hackerelite.base:login.retire.title",
                       "org.hackerelite.base:login.retire.impossible", prompt)
    end
    return nil
  end,
  confirm = function(name)
    if name ~= "" then
      host.retire_agent(name)
      host.refresh_roster()
    end
    return nil
  end
}
