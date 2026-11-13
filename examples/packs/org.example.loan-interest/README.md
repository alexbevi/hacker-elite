# Capped loan interest

Replaces org.hackerelite.base:bank.loan-interest through the public
bank-loan-interest-v2 API. It uses the selected annual-rate authority and native
arithmetic, then caps each monthly charge at five credits. Its notice text is
owned by this pack. Requires exact base 0.124.0.

The host-free initializer uses the default monthly seed; body-9 persistence
retains it through restart. Live shared-world updates apply the selected rule
and publish loan, notice and deadline together after C++ preflight. This example
is checked independently of the default rule. L3c compares full recurring state
across session/process restarts and displays the capped loan and notice through
the existing bank/account/mail UI. See
[acceptance](../../../docs/evidence/recurring-interest.md). It has no saved Lua
state or retail assets.
