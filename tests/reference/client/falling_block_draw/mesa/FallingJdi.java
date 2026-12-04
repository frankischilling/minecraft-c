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

/** Passive original source/GL order and actual NW draw-entry buffer observations. */
public final class FallingJdi {
    static final Map<String, Set<String>> METHODS = Map.ofEntries(
        Map.entry("gn", Set.of("a(Lju;DDDFF)V", "a(Lsn;DDDFF)V")),
        Map.entry("bw", Set.of("a(Ljava/lang/String;)V")),
        Map.entry("cv", Set.of("a(Luu;Lfd;III)V", "a(Luu;DDDI)V", "b(Luu;DDDI)V", "c(Luu;DDDI)V",
                               "d(Luu;DDDI)V", "e(Luu;DDDI)V", "f(Luu;DDDI)V")),
        Map.entry("nw", Set.of("*")), Map.entry("uu", Set.of("d(Lxp;III)F", "a(I)I", "a(II)I")),
        Map.entry("fd", Set.of("c(III)F", "a(IIIZ)I", "n(III)I", "c(II)Llm;")),
        Map.entry("ju", Set.of("k()Lfd;")),
        Map.entry("ji", Set.of("b(Ljava/lang/String;)I", "b(I)V")),
        Map.entry("in", Set.of("b(D)I")));

    final VirtualMachine vm;
    final PrintWriter journal;
    final List<EventRequest> requests = new ArrayList<>();
    final List<Object> events = new ArrayList<>();
    final Set<String> pinned = new HashSet<>();
    ReferenceType helper;
    int active = -1;
    int completed;
    long emittedBytes;

    FallingJdi(VirtualMachine vm, PrintWriter journal) {
        this.vm = vm;
        this.journal = journal;
    }

    static void need(boolean condition, String message) {
        if (!condition)
            throw new IllegalStateException(message);
    }

    static Map<String, Object> map(Object... values) {
        return ConstructorJson.map(values);
    }

    static Object site(Location location) {
        return map("class", location.declaringType().name(), "method", location.method().name(),
                   "descriptor", location.method().signature(), "pc", location.codeIndex());
    }

    static Field find(ObjectReference object, String name) {
        for (Field field : object.referenceType().allFields())
            if (!field.isStatic() && field.name().equals(name))
                return field;
        throw new IllegalStateException("actual field " + name);
    }

    static Object scalar(Value value) {
        if (value == null || value instanceof VoidValue)
            return null;
        if (value instanceof BooleanValue)
            return ((BooleanValue)value).value();
        if (value instanceof ByteValue)
            return (int)((ByteValue)value).value();
        if (value instanceof ShortValue)
            return (int)((ShortValue)value).value();
        if (value instanceof IntegerValue)
            return ((IntegerValue)value).value();
        if (value instanceof LongValue)
            return map("J", String.format(Locale.ROOT, "%016x", ((LongValue)value).value()));
        if (value instanceof FloatValue)
            return String.format(Locale.ROOT, "%08x",
                                 Float.floatToRawIntBits(((FloatValue)value).value()));
        if (value instanceof DoubleValue)
            return String.format(Locale.ROOT, "%016x",
                                 Double.doubleToRawLongBits(((DoubleValue)value).value()));
        if (value instanceof StringReference)
            return ((StringReference)value).value();
        ObjectReference reference = (ObjectReference)value;
        return map("class", reference.referenceType().name());
    }

    static Object primitives(ObjectReference object) {
        Map<String, Object> result = new TreeMap<>();
        for (Field field : object.referenceType().allFields())
            if (!field.isStatic() &&
                Set.of("boolean", "int", "float", "double", "long").contains(field.typeName()))
                result.put(field.name(), scalar(object.getValue(field)));
        return result;
    }

    ObjectReference root(String name) {
        return (ObjectReference)helper.getValue(helper.fieldByName(name));
    }

    Object geometry(ObjectReference receiver) {
        need(receiver.equals(root("tess")), "actual singleton NW draw receiver");
        int count = ((IntegerValue)receiver.getValue(find(receiver, "o"))).value();
        need(count == 288, "one actual 288-word falling block batch");
        ArrayReference backing = (ArrayReference)receiver.getValue(find(receiver, "g"));
        List<String> words = new ArrayList<>();
        for (Value value : backing.getValues(0, count))
            words.add(String.format(Locale.ROOT, "%08x", ((IntegerValue)value).value()));
        ObjectReference block = root("block");
        List<Object> bounds = new ArrayList<>();
        for (String name : List.of("bs", "bt", "bu", "bv", "bw", "bx"))
            bounds.add(scalar(block.getValue(find(block, name))));
        return map("cv", primitives(root("observedCv")), "nw", primitives(receiver), "bounds",
                   bounds, "words", words);
    }

    static List<Object> frames(ThreadReference thread) throws Exception {
        List<Object> frames = new ArrayList<>();
        for (StackFrame frame : thread.frames())
            frames.add(site(frame.location()));
        return frames;
    }

    void emit(Object record) {
        String text = ConstructorJson.json(record);
        emittedBytes += text.length() + 1;
        need(emittedBytes <= 64L * 1024 * 1024, "bounded passive journal");
        journal.println(text);
        journal.flush();
        need(!journal.checkError(), "complete passive journal");
    }

    void event(Object value) {
        need(events.size() < 8192, "bounded actual call events");
        events.add(map("sequence", events.size(), "value", value));
    }

    boolean selected(Method method) {
        Set<String> names = METHODS.getOrDefault(method.declaringType().name(), Set.of());
        return names.contains("*") || names.contains(method.name() + method.signature());
    }

    void pin(Method method) throws Exception {
        String identity = method.declaringType().name() + method.name() + method.signature();
        if (!pinned.add(identity))
            return;
        byte[] code = method.bytecodes();
        String hash = HexFormat.of().formatHex(MessageDigest.getInstance("SHA-256").digest(code));
        emit(map("event", "code", "class", method.declaringType().name(), "method", method.name(),
                 "descriptor", method.signature(), "bytes", code.length, "sha256", hash));
    }

    void begin(int next) {
        if (active >= 0) {
            emit(map("event", "call", "case", active, "events", new ArrayList<>(events)));
            ++completed;
        }
        active = next;
        events.clear();
        for (EventRequest request : requests)
            request.setEnabled(active >= 0);
    }

    void run() throws Exception {
        EventRequestManager manager = vm.eventRequestManager();
        ClassPrepareRequest prepare = manager.createClassPrepareRequest();
        prepare.addClassFilter("FallingObservation");
        prepare.setSuspendPolicy(EventRequest.SUSPEND_ALL);
        prepare.enable();
        Set<String> classes = new HashSet<>(METHODS.keySet());
        classes.add("org.lwjgl.opengl.GL11");
        for (String name : classes) {
            MethodEntryRequest entry = manager.createMethodEntryRequest();
            entry.addClassFilter(name);
            entry.setSuspendPolicy(EventRequest.SUSPEND_ALL);
            requests.add(entry);
            MethodExitRequest exit = manager.createMethodExitRequest();
            exit.addClassFilter(name);
            exit.setSuspendPolicy(EventRequest.SUSPEND_ALL);
            requests.add(exit);
        }
        ExceptionRequest exception = manager.createExceptionRequest(null, true, true);
        exception.setSuspendPolicy(EventRequest.SUSPEND_ALL);
        requests.add(exception);
        boolean alive = true;
        while (alive) {
            EventSet set = vm.eventQueue().remove(60000);
            need(set != null, "passive event deadline");
            for (Event received : set) {
                if (received instanceof ClassPrepareEvent) {
                    helper = ((ClassPrepareEvent)received).referenceType();
                    ModificationWatchpointRequest watch =
                        manager.createModificationWatchpointRequest(helper.fieldByName("active"));
                    watch.setSuspendPolicy(EventRequest.SUSPEND_ALL);
                    watch.enable();
                } else if (received instanceof ModificationWatchpointEvent) {
                    begin(((IntegerValue)((ModificationWatchpointEvent)received).valueToBe())
                              .value());
                } else if (active >= 0 && received instanceof MethodEntryEvent) {
                    MethodEntryEvent entry = (MethodEntryEvent)received;
                    Method method = entry.method();
                    boolean gl = method.declaringType().name().equals("org.lwjgl.opengl.GL11") &&
                                 !method.name().startsWith("ngl");
                    if (!gl && !selected(method))
                        continue;
                    if (!gl)
                        pin(method);
                    StackFrame frame = entry.thread().frame(0);
                    List<Object> arguments = new ArrayList<>();
                    for (Value argument : frame.getArgumentValues())
                        arguments.add(scalar(argument));
                    Map<String, Object> record =
                        map("kind", gl ? "GL_ENTRY" : "ENTRY", "site", site(entry.location()),
                            "receiver", scalar(frame.thisObject()), "arguments", arguments);
                    if (!gl && method.declaringType().name().equals("nw") &&
                        method.name().equals("a") && method.signature().equals("()V")) {
                        record.put("geometry", geometry(frame.thisObject()))
                        ;
                        record.put("frames", frames(entry.thread()))
                        ;
                    }
                    event(record);
                } else if (active >= 0 && received instanceof MethodExitEvent) {
                    MethodExitEvent exit = (MethodExitEvent)received;
                    Method method = exit.method();
                    boolean gl = method.declaringType().name().equals("org.lwjgl.opengl.GL11") &&
                                 !method.name().startsWith("ngl");
                    if (gl || selected(method))
                        event(map("kind", gl ? "GL_RETURN" : "RETURN", "site",
                                  site(exit.location()), "result", scalar(exit.returnValue())));
                } else if (active >= 0 && received instanceof ExceptionEvent) {
                    ExceptionEvent failure = (ExceptionEvent)received;
                    event(map("kind", "EXCEPTION", "site", site(failure.location()), "class",
                              failure.exception().referenceType().name().replace('.', '/'),
                              "frames", frames(failure.thread()), "catch",
                              failure.catchLocation() == null ? null
                                                              : site(failure.catchLocation())));
                } else if (received instanceof VMDeathEvent || received instanceof
                                                                   VMDisconnectEvent) {
                    alive = false;
                }
            }
            try {
                set.resume();
            } catch (VMDisconnectedException ended) {
                alive = false;
            }
        }
        need(completed == 24 && active == -1, "complete passive profile inventory");
    }

    static Thread drain(InputStream input, Path output, Process target,
                        AtomicReference<Throwable> error) {
        return new Thread(() -> {
            try (OutputStream stream = Files.newOutputStream(output)) {
                long total = 0;
                byte[] bytes = new byte[8192];
                for (int count; (count = input.read(bytes)) >= 0;) {
                    total += count;
                    need(total <= 16L * 1024 * 1024, "bounded target stream");
                    stream.write(bytes, 0, count);
                }
            } catch (Throwable failure) {
                error.compareAndSet(null, failure);
                target.destroyForcibly();
            }
        });
    }

    public static void main(String[] args) throws Exception {
        need(args.length == 9, "jdk classpath archive work natives profiles classes output mode");
        Path output = Path.of(args[7]);
        String quote = "\"";
        LaunchingConnector connector = Bootstrap.virtualMachineManager().defaultConnector();
        Map<String, Connector.Argument> options = connector.defaultArguments();
        options.get("home").setValue(args[0]);
        options.get("main").setValue("FallingObservation " + quote + args[2] + quote + " " + quote +
                                     args[3] + quote + " " + quote + args[4] + quote + " " + quote +
                                     args[5] + quote + " " + quote + args[6] + quote);
        String interpreter = args[8].equals("interpreter") ? "-Xint " : "";
        options.get("options").setValue(
            interpreter +
            "-Xverify:all -Xmx512m -Djava.awt.headless=true -Djava.security.manager=allow "
            + "--add-opens=java.base/java.util=ALL-UNNAMED -Duser.home=" + quote + args[3] + quote + " -Djava.io.tmpdir=" + quote +
            Path.of(args[3]).resolve("TEMP") + quote + " -Dorg.lwjgl.librarypath=" + quote +
            args[4] + quote + " -classpath " + quote + args[1] + quote);
        options.get("suspend").setValue("true");
        VirtualMachine vm = connector.launch(options);
        Process target = vm.process();
        AtomicReference<Throwable> failure = new AtomicReference<>();
        Thread stdout =
            drain(target.getInputStream(), output.resolve("target.stdout"), target, failure);
        Thread stderr =
            drain(target.getErrorStream(), output.resolve("target.stderr"), target, failure);
        stdout.start();
        stderr.start();
        boolean complete = false;
        try (PrintWriter journal = new PrintWriter(Files.newBufferedWriter(
                 output.resolve("journal.jsonl"), StandardCharsets.UTF_8))) {
            new FallingJdi(vm, journal).run();
            complete = true;
        } finally {
            if (!complete) {
                try {
                    vm.exit(1);
                } catch (VMDisconnectedException ignored) {
                }
                target.destroyForcibly();
            }
        }
        target.waitFor();
        stdout.join(5000);
        stderr.join(5000);
        need(!stdout.isAlive() && !stderr.isAlive() && failure.get() == null &&
                 target.exitValue() == 0,
             "complete original target and pipe drains");
        System.out.println("Read-only original Falling Sand: 24 calls");
    }
}
