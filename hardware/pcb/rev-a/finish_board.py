#!/usr/bin/env python3
"""Imports the autorouted signals (routing.ses), pours ground on the outer layers and refills."""
import os
import pcbnew

HERE = os.path.dirname(os.path.abspath(__file__))
PCB = os.path.join(HERE, "zeppl-rev-a.kicad_pcb")
b = pcbnew.LoadBoard(PCB)
assert pcbnew.ImportSpecctraSES(b, os.path.join(HERE, "routing.ses"))
for t in b.GetTracks():  # the router leaves short stubs thinner than the board rules allow
    if t.GetClass() == "PCB_TRACK" and t.GetWidth() < pcbnew.FromMM(0.13):
        t.SetWidth(pcbnew.FromMM(0.13))
    if t.GetClass() == "PCB_VIA":  # the session file still carries the old 0.25 mm drill
        t.SetDrill(pcbnew.FromMM(0.3))
FULL = [(0.4, 18.4), (24.4, 18.4), (24.4, 0.4), (85.1, 0.4), (85.1, 55.1), (74.9, 55.1), (74.9, 64.6), (10.6, 64.6), (10.6, 55.1), (0.4, 55.1)]
for layer in (pcbnew.F_Cu, pcbnew.B_Cu):
    z = pcbnew.ZONE(b)
    z.SetLayer(layer)
    z.SetNet(b.FindNet("GND"))
    z.SetAssignedPriority(0)
    z.SetLocalClearance(pcbnew.FromMM(0.25))
    z.SetMinThickness(pcbnew.FromMM(0.2))
    z.SetPadConnection(pcbnew.ZONE_CONNECTION_THERMAL)
    z.SetThermalReliefGap(pcbnew.FromMM(0.25))
    z.SetThermalReliefSpokeWidth(pcbnew.FromMM(0.3))
    z.SetIslandRemovalMode(pcbnew.ISLAND_REMOVAL_MODE_ALWAYS)
    o = z.Outline()
    o.NewOutline()
    for x, y in FULL:
        o.Append(pcbnew.VECTOR2I(pcbnew.FromMM(x + 50), pcbnew.FromMM(y + 50)))
    b.Add(z)
pcbnew.ZONE_FILLER(b).Fill(b.Zones())
pcbnew.SaveBoard(PCB, b)
print("tracks:", sum(t.GetClass() == "PCB_TRACK" for t in b.GetTracks()), "vias:", sum(t.GetClass() == "PCB_VIA" for t in b.GetTracks()))
