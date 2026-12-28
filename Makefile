owlscript:
	g++ --std=c++17 -c -O2 src/lex/lexer.cpp
	g++ --std=c++17 -c -O2 src/parse/actions.cpp
	g++ --std=c++17 -c -O2 src/parse/ast.cpp
	g++ --std=c++17 -c -O2 src/parse/parser.cpp
	g++ --std=c++17 -c -O2 src/vm/alloc.cpp
	g++ --std=c++17 -c -O2 src/compile/bcgen.cpp
	g++ --std=c++17 -c -O2 src/compile/bcopt.cpp
	g++ --std=c++17 -c -O2 src/compile/compile_expr.cpp
	g++ --std=c++17 -c -O2 src/compile/compile_stmt.cpp
	g++ --std=c++17 -c -O2 src/compile/compile_load_store.cpp
	g++ --std=c++17 -c -O2 src/compile/scopingst.cpp
	g++ --std=c++17 -c -O2 src/compile/stbuilder.cpp
	g++ --std=c++17 -c -O2 src/vm/ds/hashtable.cpp
	g++ --std=c++17 -c -O2 src/vm/ds/IndexedList.cpp
	g++ --std=c++17 -c -O2 src/vm/primitives/primitives.cpp
	g++ --std=c++17 -c -O2 src/vm/primitives/containers.cpp
	g++ --std=c++17 -c -O2 src/vm/primitives/math.cpp
	g++ --std=c++17 -c -O2 src/vm/primitives/file.cpp
	g++ --std=c++17 -c -O2 src/vm/primitives/string.cpp
	g++ --std=c++17 -c -O2 src/vm/regex/compile_dfa.cpp
	g++ --std=c++17 -c -O2 src/vm/regex/parse_re.cpp
	g++ --std=c++17 -c -O2 src/vm/regex/dfa.cpp
	g++ --std=c++17 -c -O2 src/vm/callframe.cpp
	g++ --std=c++17 -c -O2 src/vm/closure.cpp
	g++ --std=c++17 -c -O2 src/vm/constpool.cpp
	g++ --std=c++17 -c -O2 src/vm/heapitem.cpp
	g++ --std=c++17 -c -O2 src/vm/stackitem.cpp
	g++ --std=c++17 -c -O2 src/vm/gc.cpp
	g++ --std=c++17 -c -O2 src/vm/vm.cpp
	g++ --std=c++17 -c -O2 src/util/stringhash.cpp
	g++ --std=c++17 -c -O2 src/util/console_log.cpp
	g++ --std=c++17 -c -O2 src/owlscript.cpp
	g++ *.o -o owlscript

debug:
	g++ -fsanitize=address -g --std=c++17 -c src/lex/lexer.cpp
	g++ -fsanitize=address -g --std=c++17 -c src/parse/actions.cpp
	g++ -fsanitize=address -g --std=c++17 -c src/parse/ast.cpp
	g++ -fsanitize=address -g --std=c++17 -c src/parse/parser.cpp
	g++ -fsanitize=address -g --std=c++17 -c src/vm/alloc.cpp
	g++ -fsanitize=address -g --std=c++17 -c src/compile/bcgen.cpp
	g++ -fsanitize=address -g --std=c++17 -c src/compile/bcopt.cpp
	g++ -fsanitize=address -g --std=c++17 -c src/compile/compile_expr.cpp
	g++ -fsanitize=address -g --std=c++17 -c src/compile/compile_stmt.cpp
	g++ -fsanitize=address -g --std=c++17 -c src/compile/compile_load_store.cpp
	g++ -fsanitize=address -g --std=c++17 -c src/compile/scopingst.cpp
	g++ -fsanitize=address -g --std=c++17 -c src/compile/stbuilder.cpp
	g++ -fsanitize=address -g --std=c++17 -c src/util/stringhash.cpp
	g++ -fsanitize=address -g --std=c++17 -c src/vm/ds/IndexedList.cpp
	g++ -fsanitize=address -g --std=c++17 -c src/vm/ds/hashtable.cpp
	g++ -fsanitize=address -g --std=c++17 -c src/vm/primitives/primitives.cpp
	g++ -fsanitize=address -g --std=c++17 -c src/vm/primitives/containers.cpp
	g++ -fsanitize=address -g --std=c++17 -c src/vm/primitives/string.cpp
	g++ -fsanitize=address -g --std=c++17 -c src/vm/primitives/file.cpp
	g++ -fsanitize=address -g --std=c++17 -c src/vm/primitives/math.cpp
	g++ -fsanitize=address -g --std=c++17 -c src/vm/callframe.cpp
	g++ -fsanitize=address -g --std=c++17 -c src/vm/closure.cpp
	g++ -fsanitize=address -g --std=c++17 -c src/vm/constpool.cpp
	g++ -fsanitize=address -g --std=c++17 -c src/vm/gc.cpp
	g++ -fsanitize=address -g --std=c++17 -c src/vm/heapitem.cpp
	g++ -fsanitize=address -g --std=c++17 -c src/vm/stackitem.cpp
	g++ -fsanitize=address -g --std=c++17 -c src/vm/vm.cpp
	g++ -fsanitize=address -g --std=c++17 -c src/vm/regex/compile_dfa.cpp
	g++ -fsanitize=address -g --std=c++17 -c src/vm/regex/parse_re.cpp
	g++ -fsanitize=address -g --std=c++17 -c src/vm/regex/dfa.cpp
	g++ -fsanitize=address -g --std=c++17 -c src/util/console_log.cpp
	g++ -fsanitize=address -g -std=c++17 -c src/owlscript.cpp
	g++ -fsanitize=address -g *.o -o owlscript

install:
	mv owlscript /usr/local/bin

clean:
	rm *.o
