package com.opents.game;

import java.io.*;
import java.util.*;

final class FreewareSetup {
    static final String PENDING = ".opents-setup-pending";

    static int install(File destination, FreewareExtractor.Progress progress) throws IOException {
        return install(destination, "en", progress);
    }

    static int install(File destination, String language, FreewareExtractor.Progress progress) throws IOException {
        return install(destination, language, progress, false);
    }

    static boolean movie(FreewarePackage pack) {
        return pack.entries.length == 1 && pack.entries[0].name.matches("MOVIES0[123]\\.MIX");
    }

    static boolean missingMovies(File dir) {
        if (!GameLanguage.managedEnglish(dir) || new File(dir, PENDING).exists()) return false;
        for (FreewarePackage p : FreewareManifest.PACKAGES)
            if (movie(p) && !new File(dir, p.entries[0].name).isFile()) return true;
        return false;
    }

    static final class MovieFailure extends IOException {
        MovieFailure(String label, IOException cause) { super(label + " could not be downloaded. " + cause.getMessage(), cause); }
    }

    // Only write missing English movies. Never reinstall the game or replace an imported movie.
    static int addMovies(File destination, FreewareExtractor.Progress progress) throws IOException {
        if (!missingMovies(destination)) return 0;
        File work = new File(destination, ".opents-freeware-downloads");
        if (!work.isDirectory() && !work.mkdirs()) throw new IOException("Cannot create download storage.");
        File managed = new File(destination, ".opents-language-managed");
        Set<String> files = new TreeSet<>(java.nio.file.Files.readAllLines(managed.toPath()));
        int count = 0;
        for (FreewarePackage pack : FreewareManifest.PACKAGES) {
            if (!movie(pack) || new File(destination, pack.entries[0].name).isFile()) continue;
            files.add(pack.entries[0].name);
            GameLanguage.write(destination, managed.getName(), String.join("\n", files) + "\n");
            unpack(destination, work, pack, progress);
            count++;
        }
        return count;
    }

    static int install(File destination, String language, FreewareExtractor.Progress progress,
                       boolean deferMovies) throws IOException {
        FreewarePackage[] packages = GameLanguage.packages(language);
        if (!destination.isDirectory() && !destination.mkdirs()) throw new IOException("Cannot create game storage.");
        File work = new File(destination, "en".equals(language) ? ".opents-freeware-downloads" : ".opents-freeware-downloads-" + language);
        File stage = new File(work, "stage");
        if (!stage.isDirectory() && !stage.mkdirs()) throw new IOException("Cannot create download storage.");
        for (FreewarePackage pack : packages) {
            File complete = new File(work, pack.sha256 + ".complete");
            if (complete.isFile()) {
                if (!"de".equals(language)) continue;
                // Older German installs could stage a smaller menu. Replaying the
                // entire base package would overwrite the completed campaign maps.
                FreewarePackage.Entry menu = null;
                for (FreewarePackage.Entry entry : pack.entries) {
                    if ("GMENU.MIX".equals(entry.name)) menu = entry;
                }
                if (menu == null || new File(stage, menu.name).length() == menu.bytes) continue;
                pack = new FreewarePackage(pack.name, pack.label, pack.url, pack.bytes, pack.sha256,
                    pack.streamOffset, pack.packedBytes, pack.properties, pack.dictionary,
                    new FreewarePackage.Entry[] {menu});
            }
            if (movie(pack) && (deferMovies || (GameLanguage.managedEnglish(destination)
                    && new File(destination, pack.entries[0].name).isFile()))) continue;
            try { unpack(stage, work, pack, progress); }
            catch (IOException error) {
                if (!movie(pack) || error instanceof InterruptedIOException) throw error;
                throw new MovieFailure(pack.label, error);
            }
            if (!complete.isFile() && !complete.createNewFile()) throw new IOException("Cannot record completed package.");
        }
        if ("es".equals(language)) LanguageArchive.install(work, stage, progress);
        if ("de".equals(language) || "fr".equals(language)) LocalizedZip.install(work, stage, language, progress);
        File[] files = stage.listFiles();
        if (files == null || !new File(stage, "TIBSUN.MIX").isFile()) throw new IOException("Downloaded installation is incomplete.");
        // A killed final copy must return to setup rather than open a partial installation.
        new File(destination, PENDING).createNewFile();
        Arrays.sort(files, Comparator.comparing(File::getName));
        int count = 0;
        for (File file : files) {
            if (!file.getName().equals(GameFilePolicy.destinationName(file.getName()))) continue;
            progress.update("Installing " + file.getName() + "...");
            try (InputStream input = new FileInputStream(file)) {
                GameFilePolicy.copyAtomic(input, destination, file.getName(), GameFilePolicy.MAX_BYTES);
            }
            count++;
        }
        GameLanguage.finish(destination, stage, language);
        if (!new File(destination, PENDING).delete()) throw new IOException("Cannot finish setup. Retry once more.");
        for (File file : files) file.delete();
        File[] markers = work.listFiles();
        if (markers != null) for (File marker : markers) if (marker.getName().endsWith(".complete")) marker.delete();
        stage.delete(); work.delete();
        return count;
    }

    private static void unpack(File stage, File work, FreewarePackage pack,
                               FreewareExtractor.Progress progress) throws IOException {
        File source = new File(work, pack.name + ".part");
        long needed = Math.max(0, pack.bytes - source.length());
        for (FreewarePackage.Entry entry : pack.entries) needed += entry.bytes;
        if (stage.getUsableSpace() < needed + 128L * 1024 * 1024)
            throw new IOException("Not enough free storage. Allow about 2.5 GB for setup, then retry.");
        FreewareDownloader.download(pack, source, progress);
        try { FreewareExtractor.extract(source, stage, pack, progress); }
        catch (IOException e) {
            // Keep interrupted downloads, but discard a complete package with the wrong hash.
            if (source.length() == pack.bytes && e.getMessage() != null
                && e.getMessage().startsWith("Source package changed")) source.delete();
            throw e;
        }
        source.delete();
    }
}
