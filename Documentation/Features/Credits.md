# Credits rolls

A credits roll in the style of FE8's end credits, over 256-colour pictures. Here it replaces the end credits after
Chapter 22, with `OverrideEndCredits` on:

<p align="center">
  <img src="../Gifs/Credits.gif" alt="The staff credits roll" width="480"/>
</p>

- [How to use it in this repo](../../Kernel/Wizardry/VeslyCredits/README.md), including Vesly's original style and
  replacing vanilla's end credits.
- [Standalone patch](../../Standalone/credits_roll/README.md) for a clean FE8U ROM, with the same test pictures.

## At the end of the game

Vanilla's end credits are part of the Eirika and Ephraim epilogues. This campaign has no route split, so its ending
goes from the save menu straight to "Fin". With `OverrideEndCredits` on, the roll plays between the two. On a route
with an epilogue, it plays where vanilla's credits would.

The original credits code is by [Vesly](https://github.com/Veslyquix/ASM/tree/main/Credits).
