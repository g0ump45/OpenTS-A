package com.opents.game;
import java.io.*;
import java.nio.file.*;
public class GameLanguageTest {
    static void check(boolean value) { if (!value) throw new AssertionError(); }
    public static void main(String[] args) throws Exception {
        check(GameLanguage.packages("en").length == 6);
        check(GameLanguage.packages("es").length == 3);
        check(GameLanguage.packages("de").length == 3);
        check(GameLanguage.packages("fr").length == 0);
        check(GameLanguage.label("de").equals("Deutsch"));
        check(GameLanguage.label("fr").equals("Français"));
        check(GameLanguage.label("ru").equals("Русский"));
        check(GameLanguage.isSupported("ru"));
        check(!GameLanguage.supportsDownload("ru"));
        check(GameLanguage.supportsDownload("en"));
        check(GameLanguage.supportsDownload("fr"));
        check(!GameLanguage.supportsDownload("unknown"));
        for (FreewarePackage pack : GameLanguage.packages("es")) check(!pack.name.startsWith("movies"));
        try { GameLanguage.packages("unknown"); throw new AssertionError(); } catch (IOException expected) {}
        try { GameLanguage.packages("ru"); throw new AssertionError(); } catch (IOException expected) {}
        Path root = Files.createTempDirectory("opents-language-test");
        File destination = Files.createDirectory(root.resolve("destination")).toFile();
        File stage = Files.createDirectory(root.resolve("stage")).toFile();
        check(GameLanguage.readInstalled(destination).equals("en"));
        GameLanguage.recordImported(destination, "ru");
        check(GameLanguage.readInstalled(destination).equals("ru"));
        check(Files.readString(new File(destination, GameLanguage.MARKER).toPath()).equals("ru\n"));
        try { GameLanguage.recordImported(destination, "unknown"); throw new AssertionError(); } catch (IOException expected) {}
        check(GameLanguage.readInstalled(destination).equals("ru"));
        Files.writeString(new File(stage,"LANGRULE.INI").toPath(),"synthetic");
        Files.writeString(new File(destination,"LANGRULE.INI").toPath(),"synthetic");
        Files.writeString(new File(destination,"SAVEGAME.SAV").toPath(),"keep");
        GameLanguage.finish(destination,stage,"es");
        check(Files.readString(new File(destination,".opents-game-language").toPath()).trim().equals("es"));
        Files.delete(new File(stage,"LANGRULE.INI").toPath());
        GameLanguage.finish(destination,stage,"en");
        check(GameLanguage.readInstalled(destination).equals("en"));
        check(!new File(destination,"LANGRULE.INI").exists());
        check(new File(destination,"SAVEGAME.SAV").exists());
        check(GameFilePolicy.destinationName("LANGUAGE.DLL").equals("LANGUAGE.DLL"));
        check(GameFilePolicy.destinationName("GAME.DLL") == null);
        System.out.println("GameLanguageTest passed");
    }
}
