local reminded = false

return {
  activate = function()
    if reminded then
      host.request_close()
    else
      host.show_message("org.example.exit:exit.title", "org.example.exit:exit.body")
      reminded = true
    end
    return nil
  end
}
