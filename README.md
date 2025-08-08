# Voxel Game in C99 + WinAPI
This is a voxel-based game engine written entirely in **C99** using the **Windows API (WinAPI)**, with **no reliance on hardware-accelerated graphics**. The goal of the project is to explore software rendering techniques purely on the CPU through GDI and WinAPI, for educational and experimental purposes.

## About the Project

This project began as a simple experiment to render the **Utah teapot**, serving as a playground to understand 3D rasterization, polygon drawing, and the fundamentals of graphics rendering from scratch. Early milestones included:

- Drawing a triangle correctly in screen space
- Implementing and debugging **backface culling**
- Creating a basic software rasterizer
- Building a minimal 3D pipeline using only GDI

Over time, it evolved into a small voxel world prototype — a basic 3D engine that renders a block-based environment, somewhat reminiscent of familiar voxel games. The core difference is that everything here runs in **pure software**, without using OpenGL, DirectX, Vulkan, or any GPU-accelerated technology.

<img src="assets/screenshot.png" width="600"/>

## Features

- Pure C99 codebase
- Only standard WinAPI and GDI calls
- Basic 3D transformations, perspective projection, and clipping
- Software rasterizer for rendering triangles
- Simple voxel world structure
- Experimental gameplay mechanics

## Purpose

This project was created **for fun and learning**, to deeply understand the foundations of 3D rendering and game engine architecture without depending on external libraries or graphics hardware. It serves as an example of how far one can go using only the WinAPI and raw computation.

## Who Is This For?

Anyone interested in:

- Software rendering techniques
- Graphics programming in C without hardware acceleration
- Using WinAPI and GDI for 3D graphics
- Learning the inner workings of 3D pipelines

## Disclaimer

This is not a complete game engine or production-grade project. It’s a technical exploration of graphics programming. Performance is limited by GDI and the CPU, and the code is experimental in nature.
