# Surface-Based Jump System

A C++ platformer movement prototype built with **Raylib**, exploring how different surfaces can influence a character's jumping behavior through contextual data, timed phases, and movement modifiers.

## Overview

This project experiments with a jump system where the player's movement behavior depends on the type of surface they interact with.

Instead of treating every jump as a single, fixed operation, the system uses different phases and contextual information to determine which movement rules can be executed.

The main objective is to explore a more modular approach to character movement, separating collision evaluation, contextual control, and jump execution.

## Core Concepts

### 1. Surface Types

Each platform has a surface type that determines how it modifies the player's movement.

| Surface | Behavior |
|---|---|
| Arena | Reduces horizontal velocity and gravity during the initial jump phase. |
| Tierra | Maintains normal movement behavior. |
| Agua | Applies an additional vertical impulse and reduces gravity during the final jump phase. |

### 2. Contextual Control

The `ControlContext` structure provides information about the current movement situation.

It contains:

- `modifier`: Movement modifications associated with the detected surface.
- `recentPlatform`: Indicates whether a new platform interaction has occurred.
- `jumpTimeFinished`: Indicates whether the current jump timer has expired.
- `canExecuteJumpRules`: Determines whether the jump system can execute new surface-related rules.

This structure acts as an intermediary between surface evaluation and jump execution.

### 3. Jump Phases

The jump system uses an enumeration to represent different phases:

- `None`: No active surface-related jump phase.
- `Initial`: Initial jump phase, associated with Arena.
- `Permanent`: Continuous movement modification, associated with Tierra.
- `Final`: Final jump phase, associated with Agua.

The `dataJump` structure stores the information needed to manage these phases, including timers, jump permissions, and execution state.

## System Architecture

The implementation is organized around three main functions:

### `EvaluateLastCollision()`

Evaluates the player's collision with platforms and identifies the associated surface type.

It returns a `SurfaceModifier` containing the movement adjustments associated with the detected surface.

### `ControlJumpTransaction()`

Processes the current collision information and jump state.

It determines whether a new platform interaction can activate surface-related jump rules and updates the jump phase accordingly.

### `jumpSystem()`

Handles the execution of the jump mechanics.

It processes player input, coyote time, buffered jump input, and the movement modifications authorized by the current control context.

## Technologies

- **Language:** C++
- **Graphics and Input:** Raylib
- **Data Structures:** Structs, enums, and STL vectors.
- **Movement:** Velocity-based character movement and delta-time updates.

## Controls

| Input | Action |
|---|---|
| A / Left Arrow | Move left |
| D / Right Arrow | Move right |
| Space / W / Up Arrow | Jump |

## Project Status

This is an experimental prototype focused on exploring movement architecture and contextual jump behavior.

The implementation is intended as a foundation for further experimentation with surface interactions, jump phases, and the separation of movement evaluation from movement execution.

## Future Improvements

- Improve platform collision and landing detection.
- Refine jump phase transitions.
- Improve timer synchronization.
- Separate movement state management from input processing.
- Expand the surface modifier system with additional movement behaviors.
