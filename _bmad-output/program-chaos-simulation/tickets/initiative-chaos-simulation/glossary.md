---
type: glossary
title: "Chaos Simulation Glossary"
parent: "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md"
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
updated: "2026-12-25"
---

# Chaos Simulation Glossary

Domain vocabulary for the Chaos Simulation initiative. Hungarian terms are the
author's working terms and stay untranslated; explanations are in English.

| Term | Definition | Usage |
| --- | --- | --- |
| **léthullám** (existence wave) | The propagation of a point's existence through the simulation space, previously described in the artifacts as an expanding sphere. Each new léthullám starts from the jelenpont's position at the moment of emission and stays centered there; it does not follow the point. | Use instead of "gömb" / "sphere" for the emitted phenomenon. The geometric shape may be called a shell. |
| **szimulációs tér** (simulation space) | The simulated space in which points and léthullámok exist and the viewer moves the camera. | Use instead of "tér" / "space". |
| **jelenpont** (current point) | The first point as it moves through the simulation space; the origin from which its newly emitted léthullámok start at any moment. **Forrás** is another name for the same thing; both terms refer to one entity. | Use "jelenpont" or "forrás" interchangeably; never treat them as two entities. |
| **forrás** (source) | The same entity as the jelenpont; the point that emits léthullámok. | Synonym of "jelenpont". |
| **pont** (point) | An emitting entity in the simulation space; the first point starts at the origin (0,0,0). | - |
| **sebesség** (speed) | The rate at which a point moves through the simulation space. The forrás's speed is given by AV. | - |
| **AV (absolut velocity)** | Dimensionless ratio comparing the forrás's speed to the expansion of a léthullám, which is taken as 1. AV = 0: the jelenpont stays at the origin and the system is symmetric. AV = 0.5: léthullámok become denser in the direction of motion and the múlttérsűrűség grows. AV = 1: the jelenpont moves together with the eseményhorizont. AV > 1: the jelenpont outruns emanation and a conical form develops. | Has no unit; it is a ratio. |
| **eseményhorizont** (event horizon) | The outermost, largest, oldest léthullám. | - |
| **múlttérsűrűség** (past-space density) | The density of past léthullámok; grows in the direction of motion as AV increases (observed at AV = 0.5). | Author's term; definition may be refined. |
| **emanáció** (emanation) | The expansion of léthullámok is the fundamental measure of simulation time. The léthullám emitted at t = 0 has radius t in simulation distance units, measured from its own emission center. | AV compares the forrás's speed with the expansion rate, taken as 1. Elapsed real time is distinct from simulation time. |
| **forrás-előnézet** (source preview) | The feature that lets the viewer set the AV in a popup opened from the forrás and immediately shows the set value on the point as 3–5 small circles illustrating the form that will develop once the simulation starts. The illustration is visible only at t = 0; after the simulation starts (and during later adjustments) it is not shown. | Feature name chosen by the author. |
| **t = 0** | The stopped state before the run starts, including after Stop resets the simulation: simulation time zero. | - |
| **pillanatállj** (pause) | The state in which the running simulation's time t is frozen: the forrás and the léthullámok stop, while the camera stays free. The Play button becomes a Play/Pause toggle whose icon switches to pause while running; pressing it again continues from the frozen t. | - |
| **újrakalkulálás** (recalculation) | Changing the AV recomputes the simulation with the new AV at the unchanged t and immediately displays the recalculated state, both while running and while paused. | Do not call this "restart": t does not reset. |
| **váltott létezés** (alternating existence; also called váltakozó létezés) | A development direction in which the emission pauses periodically: the jelenpont does not stop emitting; it emits into a simulation space we cannot perceive, so the visible space shows gaps. | - |
| **komplementer megnyílvánulás** / **komplementer létezés** (complementary manifestation / complementary existence) | A branch of váltott létezés in which the other side may also be displayed beside the alternating existence. | Both names refer to the same thing. |
| **felbontásnövelés** (resolution increase) | A development direction in which the animated shells that convey the continuous, dense léthullámok become denser. | - |
| **kiáradási impulzus** (emission impulse) | A léthullám egy 1 szimulációs időegység vastagságú kibocsátási egysége: t = 0–1 között a látható, t = 1–2 között a komplementer kiáradási impulzus jön létre, és így tovább. | - |
| **kiáradási impulzushatár** (emission impulse boundary) | A kiáradási impulzus határa a 0, 1, 2, 3, … szimulációs időpontokban. | - |

## Conventions

- Prefer the Hungarian term on first mention in a document, with the English gloss in parentheses.
- Never shorten "szimulációs tér" to "tér".
