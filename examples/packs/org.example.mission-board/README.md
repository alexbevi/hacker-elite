# Training mission board

This example replaces `org.hackerelite.base:missions.board`. It initializes two
authored offers and makes them visible one rank earlier than the native rule.
These changes are custom behavior, not native mission generation.

The current slice supplies saved data and visibility policy. The C++ board page,
Accept/Contact and live offer generation are not implemented yet. Initialization
runs only for missing board state. Selecting this pack for a known-empty saved
board preserves that bank; use a fresh session to see the two offers.

The allocated IDs are engine-owned and survive save/reload. Public instructions
and eventual assigned-mission instructions have separate catalog entries.
