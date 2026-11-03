-- Initial New User status; diagrams and dialling follow in later slices.
return {
  start = function()
    host.wait(2000)
    return nil
  end,
  advance = function()
    host.reveal_status("org.hackerelite.base:onboarding.loading.connecting", 1500)
    return nil
  end
}
