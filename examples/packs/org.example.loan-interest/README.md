# Capped loan interest

Replaces org.hackerelite.base:bank.loan-interest through the public
bank-loan-interest-v2 API. It uses the selected annual-rate authority and native
arithmetic, then caps each monthly charge at five credits. Its notice text is
owned by this pack. Requires exact base 0.124.0.

The host-free initializer uses the default monthly seed; body-9 persistence
retains it through restart. The engine does not yet dispatch live charges;
shared-world publication follows in L3b3. This example
is checked independently of the default rule and will be used for recurring
save/restart/UI acceptance. It has no saved Lua state or retail assets.
