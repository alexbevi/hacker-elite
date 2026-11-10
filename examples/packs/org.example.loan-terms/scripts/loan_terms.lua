-- Deliberately differs from the default 20% introductory rate.
return {
    annual_rate = function(loan)
        return loan <= 3000 and 17 or loan <= 7000 and 40 or loan <= 10000 and 70 or 100
    end
}
