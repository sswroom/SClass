# OrganWeb photo deletion

The `userfile` table requires a nullable timestamp column named `deleteTime`.
Existing and newly uploaded photos must have `NULL` in this column.

Only the photo-day page offers deletion. The authenticated owner can delete a
photo using `POST /api/photodelete` with `fileId`, `d` (the page's day number),
and `tzQhr`. The server checks ownership and that the photo belongs to that day.
Deleted photos are excluded from active photo lists, species defaults, and
normal photo/download endpoints.

The deleted-photos page lists the signed-in user's photos using
`GET /api/deletedphotos`. Owner-only thumbnails use `GET /img/deletedphoto`.
`POST /api/photorestore` with `fileId` restores a photo within its retention
period. Both mutation endpoints return `{"status":"ok"}` or
`{"status":"failed"}`.

An environment-owned worker checks at server startup and every 24 hours.
Photos deleted **more than 30 days** ago cannot be restored and are purged:
original files, audio preview files, cached thumbnails, book references, and
database records. Failed file removal is logged and the record remains for
retry on the next check. Missing files are treated as already removed, allowing
cleanup to resume after a partial failure.
Each photo record owns a unique physical file; files are not shared by records.
Re-uploading a retained deleted photo is rejected; restore it instead.

Deploy the frontend assets together with the rebuilt server. Frontend sources
for this installation are maintained separately under
`VCClass/Release/SOrganWeb/web`.
