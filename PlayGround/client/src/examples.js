export const examples = [
    {
        title: 'Hello, IRIS',
        input: '',
        code: `start -> int() {
    print("Hello, IRIS!");
    return 0;
}
`,
    },
    {
        title: 'Variables',
        input: '4',
        code: `start -> int() {
    int count = get();
    count = count + 1;
    print(count);
    return 0;
}
`,
    },
    {
        title: 'If statement',
        input: '85',
        code: `start -> int() {
    int score = get();
    if (score > 70) {
        print("Passed");
    } else {
        print("Failed");
    }
    return 0;
}
`,
    },
    {
        title: 'For loop',
        input: '4',
        code: `start -> int() {
    int limit = get();
    for (int i = 0; i < limit; i++) {
        print(i);
    }
    return 0;
}
`,
    },
    {
        title: 'Functions',
        input: '3\n7',
        code: `larger -> int(int a, int b) {
    if (a > b) {
        return a;
    }
    return b;
}

start -> int() {
    int first = get();
    int second = get();
    print(larger(first, second));
    return 0;
}
`,
    },
    {
        title: 'Multiplication table',
        input: '7',
        code: `start -> int() {
    int number = get();
    for (int i = 1; i <= 10; i++) {
        print(number * i);
    }
    return 0;
}
`,
    },
    {
        title: 'Fibonacci sequence',
        input: '12',
        code: `fibonacci -> int(int index) {
    int current = 0;
    int next = 1;
    for (int i = 0; i < index; i++) {
        int sum = current + next;
        current = next;
        next = sum;
    }
    return current;
}

start -> int() {
    int terms = get();
    for (int index = 0; index < terms; index++) {
        print(fibonacci(index));
    }
    return 0;
}
`,
    },
    {
        title: 'Prime numbers',
        input: '50',
        code: `isPrime -> int(int number) {
    if (number < 2) {
        return 0;
    }
    int divisor = 2;
    while (divisor * divisor <= number) {
        int quotient = number / divisor;
        if (quotient * divisor == number) {
            return 0;
        }
        divisor++;
    }
    return 1;
}

start -> int() {
    int limit = get();
    for (int number = 2; number <= limit; number++) {
        if (isPrime(number) == 1) {
            print(number);
        }
    }
    return 0;
}
`,
    },
]
