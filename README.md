# AI Calendar Assistant

An intelligent calendar assistant powered by Doubao AI that scrapes website events and answers related questions.

## Features

- Web scraping and event organization
- RAG-based intelligent Q&A
- Local event data import support

## Tech Stack

- C++ / Qt
- libcurl (HTTP requests)
- nlohmann/json (JSON processing)
- Doubao AI (doubao-1-5-thinking-pro-250415)

## Usage

1. Prepare event data: Save event information to `announcements.txt`
2. Call `AI(user_input)` with your question
3. The assistant answers based on event data

## Dependencies

```bash
libcurl
nlohmann/json
Qt5/Qt6
```