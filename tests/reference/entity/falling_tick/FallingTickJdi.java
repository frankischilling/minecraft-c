import com.sun.jdi.*;
import com.sun.jdi.connect.*;
import com.sun.jdi.event.*;
import com.sun.jdi.request.*;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.security.MessageDigest;
import java.util.*;
import java.util.concurrent.atomic.AtomicReference;

/** Passive method/field/Throwable observations; no invocation or value stores. */
public final class FallingTickJdi {
    static final Map<String, Set<String>> SELECTED = Map.ofEntries(
        Map.entry("ju", Set.of("w_()V")),
        Map.entry("sn", Set.of("b(DDD)V", "K()V", "b(II)Lhl;", "a(IIF)Lhl;", "a(Liz;F)Lhl;")),
        Map.entry("fd", Set.of("a(III)I", "f(IIII)Z", "a(IIIIZI)Z", "b(Lsn;)Z")),
        Map.entry("gk", Set.of("c_(Lfd;III)Z")),
        Map.entry("hl", Set.of("<init>(Lfd;DDDLiz;)V")),
        Map.entry("iz", Set.of("<init>(III)V")));
    final VirtualMachine vm;
    final PrintWriter out;
    final List<EventRequest> requests = new ArrayList<>();
    final List<Object> events = new ArrayList<>();
    final Set<String> pinned = new HashSet<>();
    int active = -1, completed;
    long bytes;

    FallingTickJdi(VirtualMachine vm, PrintWriter out) { this.vm = vm; this.out = out; }
    static void need(boolean value, String message) { if (!value) throw new IllegalStateException(message); }
    static Object site(Location l) {
        return ConstructorJson.map("class", l.declaringType().name(), "method", l.method().name(),
                                   "descriptor", l.method().signature(), "pc", l.codeIndex());
    }
    void emit(Object value) {
        String line = ConstructorJson.json(value); bytes += line.length() + 1;
        need(bytes <= 32L * 1024 * 1024, "bounded passive journal");
        out.println(line); out.flush(); need(!out.checkError(), "complete journal");
    }
    void event(Object value) {
        need(events.size() < 16384, "bounded active events");
        events.add(value);
    }
    boolean selected(Method m) {
        return SELECTED.getOrDefault(m.declaringType().name(), Set.of()).contains(m.name() + m.signature());
    }
    void pin(Method m) throws Exception {
        String key = m.declaringType().name() + "." + m.name() + m.signature();
        if (!pinned.add(key)) return;
        byte[] code = m.bytecodes();
        emit(ConstructorJson.map("event", "code", "class", m.declaringType().name(), "method", m.name(),
             "descriptor", m.signature(), "bytes", code.length, "sha256",
             HexFormat.of().formatHex(MessageDigest.getInstance("SHA-256").digest(code))));
    }
    void begin(int next) {
        if (active >= 0) {
            emit(ConstructorJson.map("event", "call", "call", active, "events", new ArrayList<>(events)));
            ++completed;
        }
        active = next; events.clear();
        for (EventRequest request : requests) request.setEnabled(next >= 0);
    }
    void watch(ReferenceType type, String name) {
        Field field = type.fieldByName(name); need(field != null, "actual source field");
        ModificationWatchpointRequest request = vm.eventRequestManager().createModificationWatchpointRequest(field);
        request.setSuspendPolicy(EventRequest.SUSPEND_ALL); requests.add(request); request.setEnabled(active >= 0);
    }
    void run(int expected) throws Exception {
        EventRequestManager manager = vm.eventRequestManager();
        for (String name : List.of("FallingTickObservation", "ju", "sn")) {
            ClassPrepareRequest request = manager.createClassPrepareRequest();
            request.addClassFilter(name); request.setSuspendPolicy(EventRequest.SUSPEND_ALL); request.enable();
        }
        for (String name : SELECTED.keySet()) {
            MethodEntryRequest entry = manager.createMethodEntryRequest(); entry.addClassFilter(name);
            entry.setSuspendPolicy(EventRequest.SUSPEND_ALL); requests.add(entry);
            MethodExitRequest exit = manager.createMethodExitRequest(); exit.addClassFilter(name);
            exit.setSuspendPolicy(EventRequest.SUSPEND_ALL); requests.add(exit);
        }
        ExceptionRequest exception = manager.createExceptionRequest(null, true, true);
        exception.setSuspendPolicy(EventRequest.SUSPEND_ALL); requests.add(exception);
        boolean alive = true;
        while (alive) {
            EventSet set = vm.eventQueue().remove(60000); need(set != null, "passive event deadline");
            for (Event event : set) {
                if (event instanceof ClassPrepareEvent) {
                    ReferenceType type = ((ClassPrepareEvent)event).referenceType();
                    if (type.name().equals("FallingTickObservation")) {
                        ModificationWatchpointRequest request = manager.createModificationWatchpointRequest(type.fieldByName("active"));
                        request.setSuspendPolicy(EventRequest.SUSPEND_ALL); request.enable();
                    } else watch(type, type.name().equals("ju") ? "b" : "be");
                } else if (event instanceof ModificationWatchpointEvent) {
                    ModificationWatchpointEvent value = (ModificationWatchpointEvent)event;
                    if (value.field().declaringType().name().equals("FallingTickObservation")) begin(((IntegerValue)value.valueToBe()).value());
                    else if (active >= 0) {
                        Value after = value.valueToBe();
                        event(ConstructorJson.map("kind", "STORE", "site", site(value.location()),
                            "field", value.field().declaringType().name() + "." + value.field().name(),
                            "value", after instanceof BooleanValue ? ((BooleanValue)after).value() : ((IntegerValue)after).value()));
                    }
                } else if (active >= 0 && event instanceof MethodEntryEvent) {
                    MethodEntryEvent value = (MethodEntryEvent)event;
                    if (selected(value.method())) { pin(value.method()); event(ConstructorJson.map("kind", "ENTRY", "site", site(value.location()))); }
                } else if (active >= 0 && event instanceof MethodExitEvent) {
                    MethodExitEvent value = (MethodExitEvent)event;
                    if (selected(value.method())) event(ConstructorJson.map("kind", "RETURN", "site", site(value.location())));
                } else if (active >= 0 && event instanceof ExceptionEvent) {
                    ExceptionEvent value = (ExceptionEvent)event;
                    List<Object> frames = new ArrayList<>(); for (StackFrame frame : value.thread().frames()) frames.add(site(frame.location()));
                    event(ConstructorJson.map("kind", "EXCEPTION", "class", value.exception().referenceType().name().replace('.', '/'),
                        "site", site(value.location()), "frames", frames));
                } else if (event instanceof VMDeathEvent || event instanceof VMDisconnectEvent) alive = false;
            }
            try { set.resume(); } catch (VMDisconnectedException ended) { alive = false; }
        }
        need(active == -1 && completed == expected, "complete passive calls");
    }
    static Thread drain(InputStream input, Path path, Process process, AtomicReference<Throwable> failure) {
        return new Thread(() -> {
            try (OutputStream output = Files.newOutputStream(path)) {
                byte[] buffer = new byte[8192]; long total = 0;
                for (int count; (count = input.read(buffer)) >= 0;) {
                    total += count; need(total <= 16L * 1024 * 1024, "bounded target stream"); output.write(buffer, 0, count);
                }
            } catch (Throwable error) { failure.compareAndSet(null, error); process.destroyForcibly(); }
        });
    }
    public static void main(String[] args) throws Exception {
        need(args.length == 9, "JDK classpath archive work profiles classes output mode calls");
        LaunchingConnector connector = Bootstrap.virtualMachineManager().defaultConnector();
        Map<String, Connector.Argument> options = connector.defaultArguments(); String q = "\"";
        options.get("home").setValue(args[0]);
        options.get("main").setValue("FallingTickObservation " + q + args[2] + q + " " + q + args[3] + q + " " + q + args[4] + q + " " + q + args[5] + q);
        options.get("options").setValue((args[7].equals("interpreter") ? "-Xint " : "") +
            "-Xverify:all -Xmx512m -Djava.awt.headless=true -Djava.security.manager=allow --add-opens=java.base/java.util=ALL-UNNAMED --add-opens=java.base/java.lang=ALL-UNNAMED -classpath " + q + args[1] + q);
        options.get("suspend").setValue("true");
        VirtualMachine vm = connector.launch(options); Process process = vm.process(); Path output = Path.of(args[6]);
        AtomicReference<Throwable> failure = new AtomicReference<>();
        Thread stdout = drain(process.getInputStream(), output.resolve("target.stdout"), process, failure);
        Thread stderr = drain(process.getErrorStream(), output.resolve("target.stderr"), process, failure);
        stdout.start(); stderr.start(); boolean done = false;
        try (PrintWriter writer = new PrintWriter(Files.newBufferedWriter(output.resolve("journal.jsonl"), StandardCharsets.UTF_8))) {
            new FallingTickJdi(vm, writer).run(Integer.parseInt(args[8])); done = true;
        } finally {
            if (!done) { try { vm.exit(1); } catch (VMDisconnectedException ignored) {} process.destroyForcibly(); }
            else try { vm.dispose(); } catch (VMDisconnectedException ignored) {}
        }
        process.waitFor(); stdout.join(5000); stderr.join(5000);
        need(!stdout.isAlive() && !stderr.isAlive() && failure.get() == null && process.exitValue() == 0, "complete target and drains");
        System.out.println("Passive Falling Sand: " + args[8] + " calls");
    }
}
