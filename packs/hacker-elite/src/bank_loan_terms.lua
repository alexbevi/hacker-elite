return {
    annual_rate = function(loan)
        return loan <= 3000 and 20 or loan <= 7000 and 40 or loan <= 10000 and 70 or 100
    end
}
