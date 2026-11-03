return {
  activate = function(name)
    host.show_confirmation("org.example.retirement:title",
                           "org.example.retirement:confirm", name)
    return nil
  end,
  confirm = function(name)
    host.show_prompt("org.example.retirement:title",
                     "org.example.retirement:preserved", name)
    return nil
  end
}
