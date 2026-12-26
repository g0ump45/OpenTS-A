package com.opents.game;

import java.util.concurrent.FutureTask;

public class GameInstallStateTest {
    private static void check(boolean value) {
        if (!value) throw new AssertionError();
    }

    public static void main(String[] args) throws Exception {
        GameInstallState state = new GameInstallState();
        GameInstallState.Job manual = state.begin("ru", false, "Finding files");
        check(manual != null && state.blocksGame());

        FutureTask<GameInstallState.Job> competingDownload =
            new FutureTask<>(() -> state.begin("en", true, "Preparing download"));
        new Thread(competingDownload).start();
        check(competingDownload.get() == null);
        manual.progress("Copying files");
        check(state.current() == manual && "Copying files".equals(state.current().message()));
        state.cancelDownload();
        check(!manual.isCancelled());
        state.finish(manual, "Source unavailable", false);
        check(!state.blocksGame() && !manual.isRunning());
        check("Source unavailable".equals(state.current().message()));

        GameInstallState.Job download = state.begin("en", true, "Preparing download");
        check(download != null);
        state.cancelDownload();
        check(download.isCancelled() && state.blocksGame());
        check(state.begin("ru", false, "Finding files") == null);
        state.finish(manual, "Old completion", false);
        check(download.isRunning());
        state.finish(download, "Complete", true);
        check(!state.isRunning() && state.needsRestart() && state.blocksGame());

        GameInstallState.Job retry = state.begin("ru", false, "Finding files");
        check(retry != null);
        state.finish(retry, "Source unavailable", false);
        check(state.blocksGame());
        System.out.println("PASS: single install worker, shared state, cancel, retry and restart guard");
    }
}
