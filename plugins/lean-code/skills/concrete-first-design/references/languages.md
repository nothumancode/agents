# Concrete-first design: per-language examples

All code is original and illustrative. Each section shows the premature form, the concrete form, and the compression step that becomes correct once a second real use exists.

Contents: C and C++ · Rust · Python · TypeScript · Go · Swift · Compression at the second use

## C and C++

Premature: a hierarchy for one concrete type.

```cpp
struct IExporter { virtual ~IExporter() {} virtual bool Export(const Report &R) = 0; };
struct CsvExporter : IExporter { bool Export(const Report &R) override; };
struct ExporterFactory { static IExporter *Create(ExportKind K); };   // one kind exists
```

Concrete: one function. A second format adds a second function; a shared row-writer is extracted only then.

```cpp
static bool ExportCsv(const Report *R, FILE *Out);
```

Traps: templates with one instantiation; "manager" classes that own one array; macros that hide control flow; a header per tiny type.

## Rust

Premature: a trait and a generic for one implementation.

```rust
pub trait Storage { fn save(&self, key: &str, data: &[u8]) -> std::io::Result<()>; }
pub struct FileStorage { root: std::path::PathBuf }
impl Storage for FileStorage {
    fn save(&self, key: &str, data: &[u8]) -> std::io::Result<()> { std::fs::write(self.root.join(key), data) }
}
pub struct Service<S: Storage> { storage: S }      // S is always FileStorage
```

Concrete:

```rust
pub fn save(root: &std::path::Path, key: &str, data: &[u8]) -> std::io::Result<()> {
    std::fs::write(root.join(key), data)
}
```

Traps: `Box<dyn Trait>` added only so a test can mock it (test against a temp directory instead); builders for structs with three fields (use a struct literal and `Default`); a module per type; `impl From` chains for one conversion; macros before the third repetition.

When a second backend really exists, prefer an `enum` with a `match` over a trait if you own all the variants. Use a trait when outside crates must add implementations.

## Python

Premature:

```python
from abc import ABC, abstractmethod

class BaseNotifier(ABC):
    @abstractmethod
    def send(self, user, message): ...

class EmailNotifier(BaseNotifier):
    def __init__(self, client, **kwargs):
        self.client = client
        self.options = kwargs            # no caller passes any

    def send(self, user, message):
        self.client.send(user.email, message)

class NotifierFactory:
    @staticmethod
    def create(kind="email", **kwargs):  # one kind exists
        return EmailNotifier(**kwargs)
```

Concrete:

```python
def send_email(client, user, message):
    client.send(user.email, message)
```

Traps: classes that hold no state between calls (use a function); decorators and metaclasses written for one use; `**kwargs` pass-through that hides the real parameters; a `utils.py` filled before anything is reused; inheritance to share two lines.

## TypeScript

Premature:

```ts
interface IPriceCalculator { calculate(items: Item[]): number }
class DefaultPriceCalculator implements IPriceCalculator {
  constructor(private readonly opts: { taxRate?: number; rounding?: "up" | "down" } = {}) {}
  calculate(items: Item[]): number { return items.reduce((s, i) => s + i.price, 0) * (1 + (this.opts.taxRate ?? 0)); }
}
type Item = { price: number };
```

Concrete:

```ts
type Item = { price: number };
function totalWithTax(items: Item[], taxRate: number): number {
  let sum = 0;
  for (const item of items) sum += item.price;
  return sum * (1 + taxRate);
}
```

Traps: an `IFoo` interface for every class; generic type parameters that are only ever one type; conditional and mapped types for a single shape; options objects with flags nobody sets; a DI container where passing an argument would do; wrapper hooks around one call.

## Go

Premature: an interface declared beside its only implementation.

```go
package billing

type InvoiceStore interface {
	Save(inv Invoice) error
}

type Invoice struct{ ID string }

type sqlInvoiceStore struct{}

func (s *sqlInvoiceStore) Save(inv Invoice) error { return nil }

func NewInvoiceStore() InvoiceStore { return &sqlInvoiceStore{} }
```

Concrete: export the struct and return it. A consumer that needs to substitute it declares the small interface it needs, in its own package, when that need exists.

```go
package billing

type Invoice struct{ ID string }

type InvoiceStore struct{}

func (s *InvoiceStore) Save(inv Invoice) error { return nil }
```

Traps: functional options for a constructor with one option; a package per noun; generics for one type; `interface{}`/`any` parameters "for flexibility"; channels where a function call would do.

## Swift

Premature:

```swift
protocol ImageLoading { func load(_ url: URL) async throws -> Data }
struct DefaultImageLoader: ImageLoading {
    func load(_ url: URL) async throws -> Data { try await URLSession.shared.data(from: url).0 }
}
final class Gallery<Loader: ImageLoading> { let loader: Loader; init(loader: Loader) { self.loader = loader } }
```

Concrete:

```swift
func loadImage(_ url: URL) async throws -> Data {
    try await URLSession.shared.data(from: url).0
}
```

Traps: a protocol with one conformer; generic constraints for one type; protocol extensions that serve one type; property wrappers for one property; classes where a struct would do.

Swift examples in this bundle were not compiled.

## Compression at the second use

The second report appears. Both format a header, iterate rows, and write a footer. They would change together (same house style), so compress.

Before (Python):

```python
def sales_report(rows, out):
    out.write("== Sales ==\n")
    total = 0
    for r in rows:
        out.write(f"{r.name:<20}{r.amount:>10.2f}\n")
        total += r.amount
    out.write(f"{'TOTAL':<20}{total:>10.2f}\n")

def refunds_report(rows, out):
    out.write("== Refunds ==\n")
    total = 0
    for r in rows:
        out.write(f"{r.name:<20}{r.amount:>10.2f}\n")
        total += r.amount
    out.write(f"{'TOTAL':<20}{total:>10.2f}\n")
```

After: the shared meaning is "a titled table of named amounts with a total". The total is derived, not passed in.

```python
def amount_table(title, rows, out):
    out.write(f"== {title} ==\n")
    total = 0
    for r in rows:
        out.write(f"{r.name:<20}{r.amount:>10.2f}\n")
        total += r.amount
    out.write(f"{'TOTAL':<20}{total:>10.2f}\n")

def sales_report(rows, out):   amount_table("Sales", rows, out)
def refunds_report(rows, out): amount_table("Refunds", rows, out)
```

Counter-case: a tax form and an invoice both print "name, amount" lines today. Tax law changes one and the customer changes the other. Keep them separate.
