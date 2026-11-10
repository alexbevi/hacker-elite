-- Protect the test machine instead of the default InterNIC address.
return {
    can_remove = function(address)
        return address ~= "128.185.0.4"
    end
}
