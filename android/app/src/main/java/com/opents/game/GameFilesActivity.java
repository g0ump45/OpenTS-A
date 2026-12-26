package com.opents.game;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Intent;
import android.database.Cursor;
import android.net.Uri;
import android.os.Bundle;
import android.provider.DocumentsContract;
import android.view.WindowManager;
import android.widget.*;
import java.io.*;
import java.util.*;
import java.util.zip.*;

public class GameFilesActivity extends Activity {
    private static final int FOLDER = 1, ZIP = 2;
    private TextView status, heading;
    private Button browser;
    private Button folderButton, zipButton, downloadButton, doneButton, languageButton;
    private String gameLanguage = "en";
    private static final GameInstallState INSTALL = new GameInstallState();
    private GameInstallState.Job job;

    static boolean setupRequired(File directory) {
        return INSTALL.blocksGame() || directory != null && new File(directory, FreewareSetup.PENDING).exists();
    }

    private void observeJob() {
        if (isFinishing() || isDestroyed() || job != INSTALL.current()) return;
        if (job.isRunning()) {
            status.setText(job.message());
            status.postDelayed(this::observeJob, 300);
        } else {
            imported = INSTALL.needsRestart();
            doneButton.setEnabled(true);
            finishDownload(job.message());
        }
    }
    private boolean downloading, moviesOnly;
    private long lastProgress;
    private boolean busy, imported;
    private File destination;

    private String tr(String value) { return LauncherText.get(gameLanguage, value); }

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        destination = getExternalFilesDir(null);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        LinearLayout layout = new LinearLayout(this);
        layout.setOrientation(LinearLayout.VERTICAL);
        layout.setPadding(dp(16), dp(12), dp(16), dp(12));
        layout.setBackgroundColor(0xff101a12);
        heading = new TextView(this);
        heading.setText(tr("Install game files"));
        heading.setTextColor(0xffa8e89a); heading.setTextSize(22);
        heading.setPadding(0, 0, 0, dp(8));
        layout.addView(heading);
        ScrollView scroll = new ScrollView(this);
        layout.addView(scroll, new LinearLayout.LayoutParams(-1, 0, 1));
        LinearLayout content = new LinearLayout(this);
        boolean landscape = getResources().getConfiguration().orientation
            == android.content.res.Configuration.ORIENTATION_LANDSCAPE;
        content.setOrientation(landscape ? LinearLayout.HORIZONTAL : LinearLayout.VERTICAL);
        scroll.addView(content);
        status = new TextView(this);
        status.setTextColor(0xffa8e89a); status.setTextSize(16);
        status.setPadding(0, 0, landscape ? dp(20) : 0, dp(12));
        status.setText(tr("Choose your game language, then download the freeware files or import an installation folder or ZIP.\n\nPhone settings and saves are kept. Use Wi-Fi for downloads and keep this screen open."));
        content.addView(status, landscape ? new LinearLayout.LayoutParams(0, -2, 1)
            : new LinearLayout.LayoutParams(-1, -2));
        LinearLayout actions = new LinearLayout(this);
        actions.setOrientation(LinearLayout.VERTICAL);
        content.addView(actions, landscape ? new LinearLayout.LayoutParams(0, -2, 1)
            : new LinearLayout.LayoutParams(-1, -2));
        gameLanguage = getPreferences(MODE_PRIVATE).getString("game-language", LauncherText.language(this));
        if (!Arrays.asList(GameLanguage.CODES).contains(gameLanguage)) gameLanguage = "en";
        languageButton = button(actions, "Game language: " + GameLanguage.label(gameLanguage), () -> chooseLanguage());
        downloadButton = button(actions, "Download freeware game files", () -> confirmDownload());
        LinearLayout imports = new LinearLayout(this);
        imports.setOrientation(LinearLayout.HORIZONTAL);
        actions.addView(imports, new LinearLayout.LayoutParams(-1, -2));
        folderButton = button(imports, "Choose folder", () -> choose(FOLDER));
        folderButton.setLayoutParams(new LinearLayout.LayoutParams(0, -2, 1));
        zipButton = button(imports, "Choose ZIP", () -> choose(ZIP));
        zipButton.setLayoutParams(new LinearLayout.LayoutParams(0, -2, 1));
        doneButton = button(actions, "Back", () -> { if (downloading) INSTALL.cancelDownload(); else leave(); });
        browser = button(actions, "Descargar RAR en el navegador", () -> {
            try { startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse(SpanishManifest.PAGE))); }
            catch (android.content.ActivityNotFoundException e) { status.setText("Abre este enlace en un navegador: " + SpanishManifest.PAGE); }
        });
        refreshLabels();
        moviesOnly = getIntent().getBooleanExtra("movies_only", false);
        if (moviesOnly) {
            gameLanguage = "en";
            refreshLabels();
            heading.setText("Download missing movies");
            languageButton.setVisibility(android.view.View.GONE);
            imports.setVisibility(android.view.View.GONE);
            refreshMovies();
        }
        setContentView(layout);
        imported = INSTALL.needsRestart();
        job = INSTALL.current();
        if (job != null && destination != null) {
            busy = job.isRunning();
            downloading = busy && job.download;
            if (busy) {
                browser.setEnabled(false); languageButton.setEnabled(false);
                downloadButton.setEnabled(false); folderButton.setEnabled(false); zipButton.setEnabled(false);
                doneButton.setEnabled(downloading);
                if (downloading) doneButton.setText(tr("Cancel download"));
            }
            observeJob();
        }
        if (destination == null) { status.setText(tr("Phone game storage is unavailable.")); downloadButton.setEnabled(false); folderButton.setEnabled(false); zipButton.setEnabled(false); }
    }

    private int dp(int value) {
        return Math.round(value * getResources().getDisplayMetrics().density);
    }

    private Button button(LinearLayout layout, String title, Runnable action) {
        Button button = new Button(this); button.setText(title);
        button.setOnClickListener(v -> action.run()); layout.addView(button, new LinearLayout.LayoutParams(-1, -2));
        return button;
    }

    private boolean english() { return "en".equals(gameLanguage); }

    private void refreshLabels() {
        downloadButton.setVisibility(GameLanguage.supportsDownload(gameLanguage) ? android.view.View.VISIBLE : android.view.View.GONE);
        boolean spanish = "es".equals(gameLanguage);
        browser.setVisibility(spanish ? android.view.View.VISIBLE : android.view.View.GONE);
        heading.setText(tr("Install game files"));
        languageButton.setText(tr("Game language: ") + GameLanguage.label(gameLanguage));
        downloadButton.setText(tr("Download freeware game files"));
        folderButton.setText(tr("Choose folder"));
        zipButton.setText(tr(spanish ? "Choose ZIP/RAR" : "Choose ZIP"));
        doneButton.setText(tr(imported ? "Close game" : "Back"));
        if (!english()) status.setText(tr("Summary") + "\n\n" + tr("Start"));
    }

    private void chooseLanguage() {
        if (busy) return;
        new AlertDialog.Builder(this).setTitle(tr("Choose game language"))
            .setSingleChoiceItems(GameLanguage.LABELS, Arrays.asList(GameLanguage.CODES).indexOf(gameLanguage), (dialog, which) -> {
                gameLanguage = GameLanguage.CODES[which];
                getPreferences(MODE_PRIVATE).edit().putString("game-language", gameLanguage).apply();
                refreshLabels();
                if (english()) status.setText(GameLanguage.summary(gameLanguage) + "\n\nOnly the selected language and shared game files are downloaded. Folder and ZIP imports keep the language files supplied in your installation.");
                dialog.dismiss();
            }).setNegativeButton(tr("Cancel"), null).show();
    }

    private void choose(int mode) {
        Intent intent = new Intent(mode == FOLDER ? Intent.ACTION_OPEN_DOCUMENT_TREE : Intent.ACTION_OPEN_DOCUMENT);
        if (mode == ZIP) { intent.setType("*/*"); intent.addCategory(Intent.CATEGORY_OPENABLE); }
        intent.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
        startActivityForResult(intent, mode);
    }

    @Override protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        if ((request != FOLDER && request != ZIP) || result != RESULT_OK || data == null || data.getData() == null || busy) return;
        GameInstallState.Job started = INSTALL.begin(gameLanguage, false, tr("Finding game files..."));
        if (started == null) return;
        job = started;
        busy = true;
        browser.setEnabled(false); languageButton.setEnabled(false);
        downloadButton.setEnabled(false); folderButton.setEnabled(false); zipButton.setEnabled(false); doneButton.setEnabled(false);
        Uri uri = data.getData();
        status.setText(tr("Finding game files..."));
        new Thread(() -> {
            String message;
            try {
                destination.mkdirs();
                if (request == ZIP && "es".equals(gameLanguage)) {
                    try (InputStream input = getContentResolver().openInputStream(uri)) {
                        if (input != null && input.read() == 'R' && input.read() == 'a' && input.read() == 'r' && input.read() == '!') {
                            INSTALL.finish(job, "", false);
                            runOnUiThread(() -> {
                                busy = false;
                                doneButton.setEnabled(true);
                                downloadFiles(false, uri);
                            });
                            return;
                        }
                    }
                }
                int count;
                try (GameFilePolicy.ManualImport copy = new GameFilePolicy.ManualImport(destination, FreewareSetup.PENDING)) {
                    count = request == FOLDER ? importFolder(uri, copy) : importZip(uri, copy);
                }
                GameLanguage.recordImported(destination, gameLanguage);
                if (!new File(destination, FreewareSetup.PENDING).delete()) throw new IOException("Cannot finish import.");
                imported = true;
                message = !english() ? tr("Imported ") + count + "\n\n" + tr("Reopen") : "Imported " + count + " game files.\n\nLocation: " + destination + "\n\nClose and reopen OpenTS to load the imported files.";
            } catch (OutOfMemoryError e) {
                message = tr("Not enough memory to unpack game files. Close other apps and retry.");
            } catch (Exception e) {
                message = !english() ? tr("Import stopped: ") + tr(e.getMessage()) + "\n\n" + tr("Retry import") : "Import stopped: " + e.getMessage() + "\n\nAny completed files were kept. Existing files are replaced only after each copy finishes. Choose the source again to retry.";
            }
            INSTALL.finish(job, message, imported);
            String finalMessage = message;
            runOnUiThread(() -> {
                busy = false; status.setText(finalMessage);
                browser.setEnabled(true); languageButton.setEnabled(true);
                downloadButton.setEnabled(true); folderButton.setEnabled(true); zipButton.setEnabled(true); doneButton.setEnabled(true);
                doneButton.setText(tr(imported ? "Close game" : "Back"));
            });
        }, "OpenTS-import").start();
    }

    private void refreshMovies() {
        downloadButton.setText(tr("Download missing movies"));
        downloadButton.setEnabled(FreewareSetup.missingMovies(destination));
        status.setText(tr("Download missing English cutscenes only (up to 1.09 GB). Keep this screen open. Your existing movies, saved games and settings will be kept."));
    }

    private void confirmDownload() {
        if (busy || destination == null || !GameLanguage.supportsDownload(gameLanguage)) return;
        if (moviesOnly) { downloadFiles(false); return; }
        boolean english = "en".equals(gameLanguage);
        AlertDialog.Builder prompt = new AlertDialog.Builder(this).setTitle(!english() ? tr("Install?") : "Install " + GameLanguage.label(gameLanguage) + "?")
            .setMessage(!english ? tr("Summary") + "\n\n" + tr("Source") : GameLanguage.summary(gameLanguage) + "\n\nShared files come from C&C Communications Center and Tore. Spanish uses nacho-Arg's translation. German and French use verified game-data downloads. Use Wi-Fi and keep this screen open."
                + (english ? "\n\nWithout movies, download about 147 MB now. Add missing cutscenes later under Game Controls → Check for updates." : ""))
            .setNegativeButton(tr("Cancel"), null)
            .setPositiveButton(english ? "Full game" : tr("Download"), (dialog, which) -> downloadFiles(false));
        if (english) prompt.setNeutralButton("Without movies", (dialog, which) -> downloadFiles(true));
        prompt.show();
    }

    private void downloadFiles(boolean deferMovies) { downloadFiles(deferMovies, null); }

    private void downloadFiles(boolean deferMovies, Uri rar) {
        if (busy || destination == null || !GameLanguage.supportsDownload(gameLanguage)) return;
        GameInstallState.Job started = INSTALL.begin(gameLanguage, true, tr("Preparing game-file download..."));
        if (started == null) return;
        job = started;
        busy = true; downloading = true;  lastProgress = 0;
        browser.setEnabled(false); languageButton.setEnabled(false);
        downloadButton.setEnabled(false); folderButton.setEnabled(false); zipButton.setEnabled(false);
        doneButton.setText(tr("Cancel download"));
        status.setText(tr("Preparing game-file download..."));
        new Thread(() -> {
            String message;
            try {
                FreewareExtractor.Progress report = text -> {
                    if (job.isCancelled()) throw new java.io.InterruptedIOException("Download cancelled.");
                    long now = android.os.SystemClock.elapsedRealtime();
                    if (now - lastProgress >= 500) { progress(text); lastProgress = now; }
                };
                if (rar != null) try (InputStream input = getContentResolver().openInputStream(rar)) {
                    if (input == null) throw new IOException("No se pudo abrir el RAR.");
                    LanguageArchive.importRar(destination, input, report);
                }
                int count = moviesOnly ? FreewareSetup.addMovies(destination, report)
                    : FreewareSetup.install(destination, gameLanguage, report, deferMovies);
                imported = true;
                message = !english() ? tr("Installed ") + count + "\n\n" + tr("Reopen") : "Installed " + count + " game files.\n\nTap Close game, then reopen OpenTS-A to play.";
                if (FreewareSetup.missingMovies(destination))
                    message += "\n\nAdd remaining movies later under Options → Game Controls → Check for updates.";
            } catch (FreewareSetup.MovieFailure failure) {
                INSTALL.finish(job, failure.getMessage(), imported);
                runOnUiThread(() -> {
                    if (isFinishing() || isDestroyed()) return;
                    finishDownload(failure.getMessage());
                    new AlertDialog.Builder(this).setTitle(tr("Movie download stopped"))
                        .setMessage(failure.getMessage() + "\n\nKeep completed movies and finish setup without the rest? You can resume later under Game Controls → Check for updates.")
                        .setPositiveButton(tr("Finish setup"), (d,w) -> downloadFiles(true))
                        .setNeutralButton("Retry", (d,w) -> downloadFiles(false))
                        .setNegativeButton(tr("Cancel"), null).show();
                });
                return;
            } catch (Exception e) {
                message = (moviesOnly ? "Movie download stopped. Tap Download missing movies to resume.\n" : tr("Setup stopped: ")) + tr(e.getMessage()) + "\n\n" + tr("Completed packages and partial downloads are kept.");
            } catch (OutOfMemoryError e) {
                message = tr("Not enough memory to unpack game files. Close other apps and retry.");
            }
            INSTALL.finish(job, message, imported);
            String finalMessage = message;
            runOnUiThread(() -> finishDownload(finalMessage));
        }, "OpenTS-freeware-setup").start();
    }

    private void finishDownload(String message) {
        if (isFinishing() || isDestroyed()) return;
        busy = false; downloading = false;
        browser.setEnabled(true); languageButton.setEnabled(true); downloadButton.setEnabled(true);
        folderButton.setEnabled(true); zipButton.setEnabled(true);
        if (moviesOnly) refreshMovies();
        status.setText(message);
        doneButton.setText(tr(imported ? "Close game" : "Back"));
    }

    @Override protected void onDestroy() {
        super.onDestroy();
    }

    private void progress(String text) { job.progress(tr(text)); runOnUiThread(() -> status.setText(tr(text))); }

    private void scan(Uri tree, String id, String prefix, Map<String,Uri> files, Set<String> visited, int depth) throws IOException {
        if (depth > 12 || visited.size() > 10000) throw new IOException("Folder is too large. Select the game's own installation folder.");
        if (!visited.add(id)) return;
        Uri children = DocumentsContract.buildChildDocumentsUriUsingTree(tree, id);
        String[] columns = {DocumentsContract.Document.COLUMN_DOCUMENT_ID, DocumentsContract.Document.COLUMN_DISPLAY_NAME, DocumentsContract.Document.COLUMN_MIME_TYPE};
        try (Cursor cursor = getContentResolver().query(children, columns, null, null, null)) {
            if (cursor == null) throw new IOException("Cannot read the selected folder.");
            while (cursor.moveToNext()) {
                if (files.size() > 10000) throw new IOException("Too many files. Select the game's own installation folder.");
                String childId = cursor.getString(0), name = cursor.getString(1), type = cursor.getString(2);
                if (name == null || name.contains("/") || name.contains("\\")) throw new IOException("Invalid source filename.");
                String path = GameFilePolicy.normalize(prefix + name);
                if (DocumentsContract.Document.MIME_TYPE_DIR.equals(type)) scan(tree, childId, path + "/", files, visited, depth + 1);
                else files.put(path, DocumentsContract.buildDocumentUriUsingTree(tree, childId));
            }
        }
    }

    private int importFolder(Uri tree, GameFilePolicy.ManualImport copy) throws IOException {
        Map<String,Uri> files = new LinkedHashMap<>();
        scan(tree, DocumentsContract.getTreeDocumentId(tree), "", files, new HashSet<>(), 0);
        Map<String,String> plan = GameFilePolicy.plan(files.keySet());
        long total = 0; int count = 0;
        for (Map.Entry<String,String> entry : plan.entrySet()) {
            progress("Copying " + (++count) + " of " + plan.size() + ": " + entry.getKey());
            try (InputStream source = getContentResolver().openInputStream(files.get(entry.getValue()))) {
                if (source == null) throw new IOException("Cannot open " + entry.getValue());
                total += copy.copy(source, entry.getKey(), GameFilePolicy.MAX_BYTES - total);
                imported = true;
            }
        }
        return count;
    }

    private int importZip(Uri uri, GameFilePolicy.ManualImport copy) throws IOException {
        File archive = File.createTempFile("opents-source-", ".zip", getCacheDir());
        try {
            progress("Reading ZIP. Large archives can take a few minutes...");
            try (InputStream input = getContentResolver().openInputStream(uri); FileOutputStream output = new FileOutputStream(archive)) {
                if (input == null) throw new IOException("Cannot open ZIP.");
                byte[] buffer = new byte[65536]; int length; long total = 0;
                while ((length = input.read(buffer)) != -1) {
                    total += length;
                    if (total > GameFilePolicy.MAX_BYTES) throw new IOException("ZIP is too large.");
                    output.write(buffer, 0, length);
                }
            }
            try (ZipFile zip = new ZipFile(archive)) {
                Map<String,ZipEntry> entries = new LinkedHashMap<>();
                Enumeration<? extends ZipEntry> iterator = zip.entries();
                int scanned = 0;
                while (iterator.hasMoreElements()) {
                    if (++scanned > 10000) throw new IOException("ZIP contains too many entries.");
                    ZipEntry entry = iterator.nextElement();
                    GameFilePolicy.normalize(entry.getName());
                    if (!entry.isDirectory() && entries.put(entry.getName(), entry) != null) throw new IOException("ZIP contains duplicate paths.");
                }
                Map<String,String> plan = GameFilePolicy.plan(entries.keySet());
                long required = 0;
                for (String path : plan.values()) {
                    long size = entries.get(path).getSize();
                    if (size <= 0 || size > GameFilePolicy.MAX_BYTES - required) throw new IOException("ZIP has invalid or oversized game files.");
                    required += size;
                }
                if (required > destination.getUsableSpace()) throw new IOException("Not enough free space to import this ZIP.");
                int count = 0; long total = 0;
                for (Map.Entry<String,String> entry : plan.entrySet()) {
                    progress("Importing " + (++count) + " of " + plan.size() + ": " + entry.getKey());
                    try (InputStream source = zip.getInputStream(entries.get(entry.getValue()))) {
                        total += copy.copy(source, entry.getKey(), GameFilePolicy.MAX_BYTES - total);
                        imported = true;
                    }
                }
                return count;
            }
        } finally { archive.delete(); }
    }

    @Override public void onBackPressed() { if (downloading) INSTALL.cancelDownload(); else if (!busy) leave(); }

    private void leave() {
        if (imported || INSTALL.needsRestart()) { finishAffinity(); android.os.Process.killProcess(android.os.Process.myPid()); }
        else finish();
    }
}
