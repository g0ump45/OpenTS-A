package com.opents.game;

import java.io.*;
import java.nio.file.*;
import java.nio.charset.StandardCharsets;
import java.util.*;

final class GameLanguage {
    static final String RUSSIAN = "ru";
    static final String MARKER = ".opents-game-language";
    static final String[] CODES = {"en", "es", "de", "fr", RUSSIAN};
    static final String[] LABELS = {"English", "Español", "Deutsch", "Français", "Русский"};

    static boolean isSupported(String code) {
        return Arrays.asList(CODES).contains(code);
    }

    static boolean supportsDownload(String code) {
        return isSupported(code) && !RUSSIAN.equals(code);
    }

    static String label(String code) {
        int index = Arrays.asList(CODES).indexOf(code);
        return LABELS[index < 0 ? 0 : index];
    }
    static FreewarePackage[] packages(String code) throws IOException {
        if ("en".equals(code)) return FreewareManifest.PACKAGES;
        if ("es".equals(code) || "de".equals(code)) return java.util.Arrays.copyOf(FreewareManifest.PACKAGES, 3);
        if ("fr".equals(code)) return new FreewarePackage[0];
        if (RUSSIAN.equals(code)) throw new IOException("Russian game files must be imported.");
        throw new IOException("Unsupported game language.");
    }

    static String readInstalled(File directory) {
        if (directory == null) return "en";
        File marker = new File(directory, MARKER);
        if (!marker.isFile() || marker.length() > 16) return "en";
        try {
            String code = new String(Files.readAllBytes(marker.toPath()), StandardCharsets.UTF_8).trim();
            return isSupported(code) ? code : "en";
        } catch (IOException e) {
            return "en";
        }
    }

    static void recordImported(File destination, String language) throws IOException {
        if (!isSupported(language)) throw new IOException("Unsupported game language.");
        write(destination, MARKER, language + "\n");
    }

    static void finish(File destination, File stage, String language) throws IOException {
        packages(language);
        Set<String> current = new TreeSet<>();
        File[] files = stage.listFiles();
        if (files == null) throw new IOException("Cannot read installed language files.");
        for (File file : files)
            if (file.isFile() && file.getName().equals(GameFilePolicy.destinationName(file.getName()))) current.add(file.getName());
        File managed = new File(destination, ".opents-language-managed");
        if (managed.isFile()) {
            for (String name : Files.readAllLines(managed.toPath(), StandardCharsets.UTF_8)) {
                if (!name.equals(GameFilePolicy.destinationName(name)) || current.contains(name)) continue;
                File old = new File(destination, name);
                if (old.exists() && !old.delete()) throw new IOException("Cannot replace old language file: " + name);
            }
        }
        write(destination, ".opents-language-managed", String.join("\n", current) + "\n");
        recordImported(destination, language);
    }

    private static void write(File destination, String name, String value) throws IOException {
        File temporary = new File(destination, name + ".part");
        Files.write(temporary.toPath(), value.getBytes(StandardCharsets.UTF_8));
        try {
            Files.move(temporary.toPath(), new File(destination, name).toPath(),
                StandardCopyOption.ATOMIC_MOVE, StandardCopyOption.REPLACE_EXISTING);
        } catch (AtomicMoveNotSupportedException e) {
            Files.move(temporary.toPath(), new File(destination, name).toPath(), StandardCopyOption.REPLACE_EXISTING);
        }
    }
}
