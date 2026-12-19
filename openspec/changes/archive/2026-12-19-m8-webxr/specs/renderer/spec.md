## ADDED Requirements

### Requirement: Stereo rendering
During a VR session the renderer SHALL draw the scene once per eye with that eye's view and projection into the headset's framebuffer viewports, sharing one shadow map per frame, and SHALL draw the 2D overlay on a panel in the world instead of over the window.

#### Scenario: Two eyes
- **WHEN** a VR session is active
- **THEN** the frame statistics report two eyes and the panel
