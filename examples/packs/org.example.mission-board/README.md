# Training mission board

This example replaces `org.hackerelite.base:missions.board`. It initializes two
authored offers and makes them visible one rank earlier than the native rule.
These changes are custom behavior, not native mission generation.

The authenticated C++ Mission list displays these saved offers and uses the
selected visibility policy. At initial rank 1 these minimum-rank-2 offers are
visible because of this pack's deliberate policy change. Select one for public
details; Exit BBS or Escape returns to the menu. Accept/Contact and live offer
generation remain unsupported. Initialization runs only for missing board state. Selecting this pack for a known-empty saved
board preserves that bank; use a fresh session to see the two offers.

The allocated IDs are engine-owned and survive save/reload. Public instructions
and eventual assigned-mission instructions have separate catalog entries.
