# Capped loan interest

Replaces org.hackerelite.base:bank.loan-interest through the public
bank-loan-interest-v1 API. It uses the selected annual-rate authority and native
arithmetic, then caps each monthly charge at five credits. Its notice text is
owned by this pack. Requires exact base 0.122.0.

L3b1 supplies candidate evaluation only. The engine does not yet dispatch live
charges; persisted scheduling and publication follow in L3b2/L3b3. This example
is checked independently of the default rule and will be used for recurring
save/restart/UI acceptance. It has no saved Lua state or retail assets.
