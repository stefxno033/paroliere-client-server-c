# Paroliere Client/Server in C

University project developed in C to implement a multiplayer word game over a client/server architecture with concurrent connection handling and shared game state.

## Overview

The project includes:

- TCP server and client communication
- concurrent client management with threads
- configurable game sessions and matrix generation
- trie-based dictionary loading and word validation
- score tracking and ranking updates
- timeout management and controlled shutdown with signals

## Tech stack

- C
- POSIX sockets
- pthread
- signals
- makefile-based build

## Repository contents

- `server.c`, `client.c`: core network logic
- `macro.c`, `macro.h`: shared structures, helpers, and thread-related logic
- `matrice.c`: startup and runtime configuration flow
- `makefile`: build rules
- `dictionary_ita.txt`, `crea.txt`: project resources
- `RELAZIONE PROGETTO LAB 2.pdf`: original university report

## Build

The original project was designed for a Linux-like environment and compiled with `gcc` using the provided `makefile`.

## Notes

- The code is published in the same structure used for the university assignment.
- The report is written in Italian.
