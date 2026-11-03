local reminded = false
return {
  select = function(name)
    if reminded then
      host.animate_fields(name, "CUSTOM", 30)
    else
      host.show_message("org.example.roster:select.title", "org.example.roster:select.body")
      reminded = true
    end
    return nil
  end
}
