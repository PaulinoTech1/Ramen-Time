import org.junit.Test;

/** Runs the existing main()-style host checks under Gradle's unit-test task. */
public final class HostChecksTest {
    @Test public void controllerAssignments() { ControllerAssignmentsTest.main(new String[0]); }
    @Test public void frameTiming() { FrameTimingTest.main(new String[0]); }
    @Test public void triggerReport() { TriggerReportTest.main(new String[0]); }
}
