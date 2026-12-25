package com.opents.game;

import android.app.AlertDialog;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.database.Cursor;
import android.net.Uri;
import android.os.Bundle;
import android.provider.DocumentsContract;
import android.view.View;
import android.view.WindowManager;
import android.widget.*;
import java.io.*;
import java.util.*;
import java.util.zip.*;

public class GameFilesActivity extends GameUiActivity {
    private static final int FOLDER = 1, ZIP = 2;
    private static final String GAME_LANGUAGE = "game-language";
    private TextView status;
    private Button folderButton, zipButton, downloadButton, doneButton, languageButton;
    private String gameLanguage = "en";
    private volatile boolean cancelDownload;
    private boolean downloading;
    private long lastProgress;
    private boolean busy, imported;
    private File destination;

    private static SharedPreferences setupPreferences(Context context) {
        return context.getSharedPreferences(GameFilesActivity.class.getSimpleName(), MODE_PRIVATE);
    }

    @Override protected String uiGameLanguage(Context context) {
        String selection = setupPreferences(context).getString(GAME_LANGUAGE, null);
        return GameLanguage.isSupported(selection) ? selection : super.uiGameLanguage(context);
    }

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        if (state != null) imported = state.getBoolean("imported");
        destination = getExternalFilesDir(null);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        LinearLayout layout = new LinearLayout(this);
        layout.setOrientation(LinearLayout.VERTICAL);
        layout.setPadding(dp(16), dp(12), dp(16), dp(12));
        layout.setBackgroundColor(0xff101a12);
        TextView heading = new TextView(this);
        heading.setText(R.string.setup_heading);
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
        content.addView(status, landscape ? new LinearLayout.LayoutParams(0, -2, 1)
            : new LinearLayout.LayoutParams(-1, -2));
        LinearLayout actions = new LinearLayout(this);
        actions.setOrientation(LinearLayout.VERTICAL);
        content.addView(actions, landscape ? new LinearLayout.LayoutParams(0, -2, 1)
            : new LinearLayout.LayoutParams(-1, -2));
        gameLanguage = uiGameLanguage(this);
        languageButton = button(actions, R.string.setup_choose_language, this::chooseLanguage);
        downloadButton = button(actions, R.string.setup_download, this::confirmDownload);
        LinearLayout imports = new LinearLayout(this);
        imports.setOrientation(LinearLayout.HORIZONTAL);
        actions.addView(imports, new LinearLayout.LayoutParams(-1, -2));
        folderButton = button(imports, R.string.setup_choose_folder, () -> choose(FOLDER));
        folderButton.setLayoutParams(new LinearLayout.LayoutParams(0, -2, 1));
        zipButton = button(imports, R.string.setup_choose_zip, () -> choose(ZIP));
        zipButton.setLayoutParams(new LinearLayout.LayoutParams(0, -2, 1));
        doneButton = button(actions, R.string.action_back, () -> { if (downloading) cancelDownload = true; else leave(); });
        setContentView(layout);
        showSelection(setupPreferences(this).contains(GAME_LANGUAGE));
    }

    @Override protected void onSaveInstanceState(Bundle state) {
        super.onSaveInstanceState(state);
        state.putBoolean("imported", imported);
    }

    private int dp(int value) {
        return Math.round(value * getResources().getDisplayMetrics().density);
    }

    private Button button(LinearLayout layout, int title, Runnable action) {
        Button button = new Button(this); button.setText(title);
        button.setOnClickListener(v -> action.run()); layout.addView(button, new LinearLayout.LayoutParams(-1, -2));
        return button;
    }

    private void updateControls() {
        boolean canImport = !busy && destination != null;
        boolean download = GameLanguage.supportsDownload(gameLanguage);
        languageButton.setEnabled(!busy);
        downloadButton.setVisibility(download ? View.VISIBLE : View.GONE);
        downloadButton.setEnabled(canImport && download);
        folderButton.setEnabled(canImport);
        zipButton.setEnabled(canImport);
        doneButton.setEnabled(!busy || downloading);
        doneButton.setText(downloading ? R.string.setup_cancel_download
            : needsRestart() ? R.string.setup_close_game : R.string.action_back);
    }

    private int languageSummary() {
        switch (gameLanguage) {
            case "de": return R.string.setup_summary_de;
            case "fr": return R.string.setup_summary_fr;
            case "es": return R.string.setup_summary_es;
            default: return R.string.setup_summary_en;
        }
    }

    private void showSelection(boolean chosen) {
        languageButton.setText(getString(R.string.setup_language, GameLanguage.label(gameLanguage)));
        updateControls();
        if (destination == null) status.setText(R.string.setup_storage_unavailable);
        else if (!GameLanguage.supportsDownload(gameLanguage)) status.setText(R.string.setup_russian_import_only);
        else if (chosen) status.setText(getString(languageSummary()) + "\n\n" + getString(R.string.setup_language_details));
        else status.setText(R.string.setup_intro);
    }

    private void chooseLanguage() {
        if (busy) return;
        new AlertDialog.Builder(this).setTitle(R.string.setup_choose_language)
            .setSingleChoiceItems(GameLanguage.LABELS, Arrays.asList(GameLanguage.CODES).indexOf(gameLanguage), (dialog, which) -> {
                String selection = GameLanguage.CODES[which];
                boolean localeChanged = GameLanguage.RUSSIAN.equals(selection) != GameLanguage.RUSSIAN.equals(gameLanguage);
                gameLanguage = selection;
                setupPreferences(this).edit().putString(GAME_LANGUAGE, gameLanguage).apply();
                dialog.dismiss();
                if (localeChanged) recreate();
                else showSelection(true);
            }).setNegativeButton(R.string.action_cancel, null).show();
    }

    private void choose(int mode) {
        Intent intent = new Intent(mode == FOLDER ? Intent.ACTION_OPEN_DOCUMENT_TREE : Intent.ACTION_OPEN_DOCUMENT);
        if (mode == ZIP) { intent.setType("*/*"); intent.addCategory(Intent.CATEGORY_OPENABLE); }
        intent.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
        startActivityForResult(intent, mode);
    }

    @Override protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        if ((request != FOLDER && request != ZIP) || result != RESULT_OK || data == null
            || data.getData() == null || busy || destination == null) return;
        busy = true;
        updateControls();
        Uri uri = data.getData();
        status.setText(R.string.setup_finding_files);
        new Thread(() -> {
            String message;
            try (GameFilePolicy.ManualImport copy = new GameFilePolicy.ManualImport(destination, FreewareSetup.PENDING)) {
                if (!destination.isDirectory() && !destination.mkdirs())
                    throw new IOException(getString(R.string.setup_storage_unavailable));
                int count = request == FOLDER ? importFolder(uri, copy) : importZip(uri, copy);
                imported = count > 0;
                GameLanguage.recordImported(destination, gameLanguage);
                if (!new File(destination, FreewareSetup.PENDING).delete())
                    throw new IOException(getString(R.string.setup_finish_import_failed));
                message = getString(R.string.setup_import_done, count, destination);
            } catch (Exception e) {
                message = getString(R.string.setup_import_stopped, e.getMessage());
            }
            String finalMessage = message;
            runOnUiThread(() -> {
                busy = false; status.setText(finalMessage);
                updateControls();
            });
        }, "OpenTS-import").start();
    }

    private void confirmDownload() {
        if (busy || destination == null || !GameLanguage.supportsDownload(gameLanguage)) return;
        new AlertDialog.Builder(this).setTitle(getString(R.string.setup_confirm_title, GameLanguage.label(gameLanguage)))
            .setMessage(getString(languageSummary()) + "\n\n" + getString(R.string.setup_confirm_details))
            .setNegativeButton(R.string.action_cancel, null)
            .setPositiveButton(R.string.action_download, (dialog, which) -> downloadFiles()).show();
    }

    private void downloadFiles() {
        busy = true; downloading = true; cancelDownload = false; lastProgress = 0;
        updateControls();
        status.setText(R.string.setup_preparing_download);
        new Thread(() -> {
            String message;
            try {
                int count = FreewareSetup.install(destination, gameLanguage, text -> {
                    if (cancelDownload) throw new java.io.InterruptedIOException(getString(R.string.download_cancelled));
                    long now = android.os.SystemClock.elapsedRealtime();
                    if (now - lastProgress >= 500) { progress(text); lastProgress = now; }
                });
                imported = true;
                message = getString(R.string.setup_download_done, count);
            } catch (Exception e) {
                message = getString(R.string.setup_download_stopped, e.getMessage());
            } catch (OutOfMemoryError e) {
                message = getString(R.string.setup_download_memory);
            }
            String finalMessage = message;
            runOnUiThread(() -> {
                busy = false; downloading = false; status.setText(finalMessage);
                updateControls();
            });
        }, "OpenTS-freeware-setup").start();
    }

    @Override protected void onDestroy() {
        cancelDownload = true;
        super.onDestroy();
    }

    private void progress(String text) { runOnUiThread(() -> status.setText(text)); }

    private void scan(Uri tree, String id, String prefix, Map<String,Uri> files, Set<String> visited, int depth) throws IOException {
        if (depth > 12 || visited.size() > 10000) throw new IOException(getString(R.string.setup_folder_large));
        if (!visited.add(id)) return;
        Uri children = DocumentsContract.buildChildDocumentsUriUsingTree(tree, id);
        String[] columns = {DocumentsContract.Document.COLUMN_DOCUMENT_ID, DocumentsContract.Document.COLUMN_DISPLAY_NAME, DocumentsContract.Document.COLUMN_MIME_TYPE};
        try (Cursor cursor = getContentResolver().query(children, columns, null, null, null)) {
            if (cursor == null) throw new IOException(getString(R.string.setup_folder_unreadable));
            while (cursor.moveToNext()) {
                if (files.size() > 10000) throw new IOException(getString(R.string.setup_folder_too_many));
                String childId = cursor.getString(0), name = cursor.getString(1), type = cursor.getString(2);
                if (name == null || name.contains("/") || name.contains("\\")) throw new IOException(getString(R.string.setup_bad_filename));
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
            progress(getString(R.string.setup_copying, ++count, plan.size(), entry.getKey()));
            try (InputStream source = getContentResolver().openInputStream(files.get(entry.getValue()))) {
                if (source == null) throw new IOException(getString(R.string.setup_cannot_open, entry.getValue()));
                total += copy.copy(source, entry.getKey(), GameFilePolicy.MAX_BYTES - total);
            }
        }
        return count;
    }

    private int importZip(Uri uri, GameFilePolicy.ManualImport copy) throws IOException {
        File archive = File.createTempFile("opents-source-", ".zip", getCacheDir());
        try {
            progress(getString(R.string.setup_reading_zip));
            try (InputStream input = getContentResolver().openInputStream(uri); FileOutputStream output = new FileOutputStream(archive)) {
                if (input == null) throw new IOException(getString(R.string.setup_zip_unreadable));
                byte[] buffer = new byte[65536]; int length; long total = 0;
                while ((length = input.read(buffer)) != -1) {
                    total += length;
                    if (total > GameFilePolicy.MAX_BYTES) throw new IOException(getString(R.string.setup_zip_large));
                    output.write(buffer, 0, length);
                }
            }
            try (ZipFile zip = new ZipFile(archive)) {
                Map<String,ZipEntry> entries = new LinkedHashMap<>();
                Enumeration<? extends ZipEntry> iterator = zip.entries();
                int scanned = 0;
                while (iterator.hasMoreElements()) {
                    if (++scanned > 10000) throw new IOException(getString(R.string.setup_zip_too_many));
                    ZipEntry entry = iterator.nextElement();
                    GameFilePolicy.normalize(entry.getName());
                    if (!entry.isDirectory() && entries.put(entry.getName(), entry) != null) throw new IOException(getString(R.string.setup_zip_duplicate));
                }
                Map<String,String> plan = GameFilePolicy.plan(entries.keySet());
                long required = 0;
                for (String path : plan.values()) {
                    long size = entries.get(path).getSize();
                    if (size <= 0 || size > GameFilePolicy.MAX_BYTES - required) throw new IOException(getString(R.string.setup_zip_invalid));
                    required += size;
                }
                if (required > destination.getUsableSpace()) throw new IOException(getString(R.string.setup_zip_space));
                int count = 0; long total = 0;
                for (Map.Entry<String,String> entry : plan.entrySet()) {
                    progress(getString(R.string.setup_importing, ++count, plan.size(), entry.getKey()));
                    try (InputStream source = zip.getInputStream(entries.get(entry.getValue()))) {
                        total += copy.copy(source, entry.getKey(), GameFilePolicy.MAX_BYTES - total);
                    }
                }
                return count;
            }
        } finally { archive.delete(); }
    }

    @Override public void onBackPressed() { if (downloading) cancelDownload = true; else if (!busy) leave(); }

    private boolean needsRestart() {
        return imported || (destination != null && new File(destination, FreewareSetup.PENDING).isFile());
    }

    private void leave() {
        if (needsRestart()) {
            finishAffinity();
            android.os.Process.killProcess(android.os.Process.myPid());
        }
        else finish();
    }
}
