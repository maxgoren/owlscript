# Owlscript

Owlscript is a general purpose multi-paradigm programming language
with a focus of blending concepts from functional programming and procedural programming, 
with ideas stemming from object oriented programming. 

## Notable Features
First class functions, lexical scoping, user defined structs, 
garbage collection, lambda functions, dynamic lists, associative arrays,
regular expressions and much more.

Running on the Glaux VM, programmers can write code interactively via the REPL
or run saved programs from disk. The `scripts` folder contains implementations 
of classic algorithms such as quicksort, mergesort, and red black trees.

## A Quick Tour

Variable assignment uses the let keyword, with variables being dynamically typed.
```
    let x := 13;
    let y := "hello there";
```

print outputs the variable to stdout, println does as well, with an appended new line character.
```
    print x;
    println y;
```

lists can be explicitly declared or generated from a range expression
```
    let xs := [1, 2, 3, 4, 5];
    let ys := [ 1 .. 5];
```

list elements can be accessed by index, and their length obtained with the size() method.
```
    let idx := 0;
    while (idx < xs.size()) {
        println xs[idx];
        idx++;
    }
```

other built in list methods include push(), pop(), append(), and empty()
```
    list.empty() == (list.size() == 0)
    list.push(13);
    list.append(42);
```

lists can also be iterated over using a foreach loop
```
    for (n of xs) {
        println t;
    }
```

In addition to lists, hashmaps are available for mapping associations using non-numerical keys
```
    let hx := [{ "associative" : "arrays", "use hashtables" : "under the hood" }];
    println hx["associative"];
    hx["use hashtables"] := "for great power";
```

Hashmaps support add(), getAt(), erase(), and contains() operations
```
     let hx := [{ }];
     hx.add("programming", "should be fun");
     if (hx.contains("programming")) {
         println hx.getAt("programming");
     }
```

lambdas composed of a single simple expression can be written with the arrow operator, otherwise a lambda can apply to a block of code.
```
    let ex := &(let m, let n) -> m+n;

    let yx := &(let m) { return m+n; };
```

lambdas can also be anonymous/executed in place.
```
    &(let msg) { let t := "hi " + msg; println t; return t;}("world");
```

procedures can be defined using either def or fn, both of which are syntactic sugar for lambda blocks.
```
    def fib(let k) {
        if (k < 2) {
            return 1;
        }
        return fib(k-1)+fib(k-2);
    }
```

user defined classes have _implicit_ constructors, which assign the result of supplied expressions in order of declaration
```
    class Node {
        let data;
        let left;
        let right;
    }

    let nn := new Node(42, nil, nil);
    nn.left := new Node(12, nil, new Node(15, nil, nil));
```

Accessing class members from within methods _requires_ the use of the `this` keyword
```
    class Example {
        let info;
        let data;
        def setInfo(let x) {
            this.info := x;
        }
        def getInfo() {
            return this.info;
        }
        def getData() {
            return this.data;
        }
    };
```

set comprehensions allow for succintly building lists quickly using both named and unnamed functions:
```
    def odd(let q) { 
        return q % 2 != 0; 
    }
    let even := &(let i) -> { !odd(i); };
    let xs := [ 13, 42, 86, 11, 24, 9];
    println [ 1 .. 10 as fact if even ];
    println [ 5 .. 20 as fib if odd ];
    println [ xs as &(let i) -> { i+i; } ];
    println [ xs as &(let i) -> { i+i; } if odd ];
```


File handling is done through a simple API
Writing to a new file:
```
    let q := file_open("dshk.txt", "w");
    file_write(q, "myaaaa see, nobody messes with the frog, see?");
    file_close(q);
```

Reading an existing file:
```
    let j := file_open("dshk.txt", "r");
    let contents := file_read_all(j);
    println contents;
    file_close(j);
```
