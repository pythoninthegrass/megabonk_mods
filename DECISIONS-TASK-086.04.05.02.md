# Decisions for TASK-086.04.05.02

## Rarity set and weights
- Options: uniform over Rare, Epic, Legendary; weighted toward Rare; include Common.
- Chosen: uniform over Rare, Epic, Legendary (`ExtraShrines.VendorRarities`). Recommendation: keep, and revisit weights only after playtesting.

## Guaranteed Shady Guy interaction
- Options: keep `shadyGuy` in `guaranteedShrineKinds` (a run holds up to 3 vendor Shady Guys plus the guaranteed one); drop it from the guarantee; make `SHRINE_TOTAL` count vendors.
- Chosen: keep it, as the task text required. Recommendation: after playtesting, consider dropping the guarantee so three vendor Shady Guys are the whole supply.

## A coordinate in both shrineSpots and vendorSpots
- Options: vendor wins (skip the shrine spot); both apply; reject in validation.
- Chosen: both apply, nothing special. Vendors spawn after the shrine plan, and the overlap check keeps the two apart. The generator never writes a coordinate to both lists. Recommendation: leave it.

## Filler loop counts shrineSpots only
- Moving the vendors out of `shrineSpots` would have left fewer than the 15 spots the loop used to stop at. The loop now counts only `shrineSpots`, so a regenerated level has 15 shrine spots plus up to 3 vendor spots. A 14-shrine plan then never runs short.

## Other
- `level_anchors` in the generator (outside the stated scope) now includes `vendorSpots`, so decoration stays clear of the trader buildings as before.
- Vendors use the shrine spots' `strictShrineSpots` nudging setting.
- The rarity is drawn per spot from `RunRandom.ShrinePlan` after the plan itself, so a level without vendor spots draws nothing new.
