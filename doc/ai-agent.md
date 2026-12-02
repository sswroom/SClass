# AI agent session API

- `POST /api/req` accepts the form field `q` and an optional `id`. Without
  `id` it starts a session; with `id` it continues that session and returns
  the same `{"id": <request ID>}`. Invalid or unknown IDs return HTTP 400;
  pending or processing sessions return HTTP 409. Completed and failed
  sessions can be continued, retaining their title and conversation. The
  question and answer in `/api/sess` refer to the latest request.
- `POST /api/sess` accepts the form field `id` and returns the request status,
  question, conversation and, when available, answer and token usage.
- `GET /api/sesslist` returns an array of `{"title": "...", "requestId": <ID>}`
  objects for retained sessions, ordered by request ID descending. Pass the
  `requestId` as `id` to `/api/sess`.

The title is generated asynchronously from the question in a separate,
tool-free AI session before the first question is processed. Until it is generated,
or if generation fails, the title is the original question. Title generation
errors are logged, and its token usage is not included in `/api/sess`.
Sessions are held in memory and subject to the configured session retention
limit; they do not persist across restarts.
