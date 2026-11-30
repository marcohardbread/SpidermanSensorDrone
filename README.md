# 🕷️ Spider-Sense Maze Drone | Intro to Engineering – Project 2

## Project Overview

For Project 2 in **Introduction to Engineering (ENGR 1010)**, my team, Cube 13, designed and built a Spider-Man-themed autonomous robot capable of navigating a maze using ultrasonic sensors and a combination of Arduino and LEGO SPIKE programming.

Inspired by Spider-Man's ability to sense nearby danger, the robot uses its own version of "Spider-Sense" to detect obstacles, identify available paths, and make movement decisions without requiring manual control.

## ⚙️ How It Works

The robot uses three ultrasonic sensors positioned at the front, left, and right to measure distances and identify open paths.

An Arduino processes the sensor readings and controls a servo-mounted color wheel. A color sensor connected to the LEGO SPIKE hub reads the wheel's color and translates it into movement commands.

The robot follows a right-hand navigation strategy, prioritizing right turns when multiple paths are available.

### Navigation System

| Color | Command | Action |
|---|---|---|
| 🔵 Blue | Forward | Moves forward |
| 🟢 Green | Right | Turns right |
| 🟡 Yellow | Left | Turns left |
| 🔴 Red | Stop | Stops at the exit or a dead end |

## 🔧 Hardware & Technologies

- Arduino Uno
- LEGO SPIKE Prime Hub
- HC-SR04 Ultrasonic Sensors
- Servo Motor
- Color Sensor
- DC Motors
- Custom-built robot chassis
- Arduino IDE (C/C++)
- LEGO SPIKE Programming Environment

## 💻 Programming

The project combines two programming systems:

**Arduino (C/C++)**
- Reads distance measurements from three ultrasonic sensors.
- Determines which directions are open.
- Applies right-hand navigation logic.
- Controls the servo-mounted color wheel to communicate movement commands.

**LEGO SPIKE**
- Reads the color sensor.
- Translates colors into movement commands.
- Controls the robot's motors and turning movements.

## 🎯 Project Objective

The main objective was to design, build, and program an autonomous robot capable of navigating a maze while integrating hardware, sensors, mechanical components, and programming logic.

The final demonstration involved successfully navigating the Spider-Man-themed maze and playing the Spider-Man theme upon completion.

## 👥 Team – Cube 13

- Benjamin Henderson
- Will Schaefer
- Ethan Silva
- Michael Salvato
- Marco Panduro
- Gabriel Robles

## 📚 Course

**ENGR 1010 – Introduction to Engineering**  
**Project 2 – Autonomous Maze Navigation Robot**  
**November 2026**
